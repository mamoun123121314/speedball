#include "match/match.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <utility>

namespace speedball {
namespace {

constexpr float slop = .001f;
Vec2 operator+(Vec2 a, Vec2 b) { return {a.x+b.x, a.y+b.y}; }
Vec2 operator-(Vec2 a, Vec2 b) { return {a.x-b.x, a.y-b.y}; }
Vec2 operator*(Vec2 a, float scale) { return {a.x*scale, a.y*scale}; }
float dot(Vec2 a, Vec2 b) { return a.x*b.x + a.y*b.y; }

constexpr int max_momentum_hits = 3;
// Use the visible body for ball hits while keeping the smaller movement collider.
constexpr Vec2 player_ball_half{7.f, 12.f};
constexpr Vec2 player_ball_center{0.f, 5.f};
constexpr float ball_gravity = 224.f;
constexpr int dash_pop_ticks = 9;
// The four idle sprites are roughly 25 arena units tall, excluding transparent padding.
constexpr float dash_pop_height = 1.5f * 25.f;

enum class Boundary { Solid, SideWall, Portal, Goal };
struct Hit { float time{2}; Vec2 normal{}; Boundary boundary{}; Side defending{}; };

Hit sweep_box(Vec2 start, Vec2 delta, arena::Box b)
{
    const auto slab = [](float p, float d, float low, float high, float& entry, float& exit) {
        if (d == 0) {
            entry = -std::numeric_limits<float>::infinity();
            exit = -entry;
            return p > low && p < high;
        }
        entry = (low - p) / d;
        exit = (high - p) / d;
        if (entry > exit) std::swap(entry, exit);
        return true;
    };
    float nx, fx, ny, fy;
    if (!slab(start.x, delta.x, b.left, b.right, nx, fx) ||
        !slab(start.y, delta.y, b.bottom, b.top, ny, fy)) return {};
    const float enter = std::max(nx, ny);
    if (enter < -slop || enter > 1 || enter >= std::min(fx, fy)) return {};
    return {std::max(0.f, enter), nx > ny ? Vec2{delta.x > 0 ? -1.f : 1.f, 0}
                                         : Vec2{0, delta.y > 0 ? -1.f : 1.f}};
}

// Sweep the outward AABB corner against the playable side of a quarter circle.
Hit sweep_corner(Vec2 p, Vec2 d, Vec2 half, const arena::Corner& c)
{
    const Vec2 q{p.x + c.sx*half.x - c.cx, p.y + c.sy*half.y - c.cy};
    const float a = dot(d,d), b = dot(q,d);
    const float discriminant = b*b - a*(dot(q,q) - c.radius*c.radius);
    if (a == 0 || discriminant < 0) return {};
    const float t = (-b + std::sqrt(discriminant))/a;
    if (t < -slop || t > 1) return {};
    const Vec2 at = q + d*t;
    if (at.x*c.sx < 0 || at.y*c.sy < 0 || dot(at,d) <= 0) return {};
    return {std::max(0.f,t), at*(-1.f/c.radius)};
}

bool advance(const arena::Layout& layout, Body& body, float rate, int seat, TickEvents& events, BallMomentum* momentum = nullptr,
             bool* straight_shot = nullptr, float* goal_fraction = nullptr)
{
    const bool ball = momentum != nullptr;
    bool wrapped = false;
    body.grounded = false;
    float remaining = tick_seconds * rate;
    for (int i = 0; i < 8 && remaining > 0; ++i) {
        const Vec2 p = body.position;
        const Vec2 d = body.velocity * remaining;
        Hit hit;
        const auto check_wall = [&](float distance, float travel, Vec2 normal, bool horizontal) {
            if (travel <= 0 || distance > travel) return;
            const float t = std::max(0.f, distance / travel);
            if (t >= hit.time) return;
            const Vec2 edge = p + d*t;
            Boundary boundary = horizontal ? Boundary::Solid : Boundary::SideWall;
            const float offset = horizontal ? edge.x : edge.y;
            const float radius = horizontal ? body.half.x : body.half.y;
            for (const auto& lane : layout.warps)
                if (lane.floor_ceiling == horizontal && offset-radius >= lane.low && offset+radius <= lane.high)
                    boundary = Boundary::Portal;
            hit = {t, normal, boundary};
        };
        check_wall(p.x - body.half.x - arena::field.left, -d.x, {1,0}, false);
        check_wall(arena::field.right - p.x - body.half.x, d.x, {-1,0}, false);
        check_wall(p.y - body.half.y - arena::field.bottom, -d.y, {0,1}, true);
        check_wall(arena::field.top - p.y - body.half.y, d.y, {0,-1}, true);
        if (ball) for (const auto& mouth : layout.goals) {
            using enum arena::Edge;
            const bool horizontal = arena::horizontal(mouth.edge);
            const float sign = mouth.edge == Left || mouth.edge == Floor ? 1.f : -1.f;
            const float travel = -sign * (horizontal ? d.y : d.x);
            const float distance = sign * ((horizontal ? p.y : p.x) - mouth.plane) - (horizontal ? body.half.y : body.half.x);
            if (travel <= 0 || distance < -slop || distance > travel) continue;
            const float t = std::max(0.f, distance / travel);
            const Vec2 at = p + d*t;
            const float offset = horizontal ? at.x : at.y, radius = horizontal ? body.half.x : body.half.y;
            if (t <= hit.time && offset-radius >= mouth.low && offset+radius <= mouth.high)
                hit = {t, {}, Boundary::Goal, mouth.defending_right ? Side::Right : Side::Left};
        }
        for (const auto& b : layout.solids) {
            const auto platform = sweep_box(p, d, {b.left-body.half.x, b.right+body.half.x,
                                                   b.bottom-body.half.y, b.top+body.half.y});
            if (platform.time < hit.time) hit = platform;
        }
        for (const auto& corner : layout.corners) {
            const Hit bank = sweep_corner(p,d,body.half,corner);
            if (bank.time < hit.time) hit = bank;
        }
        if (hit.time > 1) {
            body.position = p+d;
            break;
        }
        body.position = p + d*hit.time;
        remaining *= 1-hit.time;
        if (hit.boundary == Boundary::Portal) {
            if (hit.normal.x != 0)
                body.position.x = hit.normal.x > 0 ? arena::field.right-body.half.x-slop : arena::field.left+body.half.x+slop;
            else body.position.y = hit.normal.y > 0 ? arena::field.top-body.half.y-slop : arena::field.bottom+body.half.y+slop;
            events.push_back({EventKind::Wrap, seat, {}, body.position});
            wrapped = true;
        } else if (hit.boundary == Boundary::Goal) {
            events.push_back({EventKind::GoalCrossing, seat, hit.defending, body.position});
            if (goal_fraction) *goal_fraction = std::clamp(1.f - remaining / static_cast<float>(tick_seconds * rate), 0.f, 1.f);
            return wrapped;
        } else {
            if (straight_shot) *straight_shot = false;
            body.position = body.position + hit.normal*slop;
            const float normal_speed = dot(body.velocity, hit.normal);
            const bool rests = hit.normal.y > 0 && (!ball || -normal_speed < 22);
            float restitution = rests ? 0 : ball ? .78f : .38f;
            if (momentum && hit.normal.y > 0) {
                *momentum = {};
            } else if (momentum && hit.boundary == Boundary::SideWall &&
                       momentum->hits > 0 && !momentum->wall_bonus_spent) {
                restitution += .07f * momentum->hits;
                momentum->wall_bonus_spent = true;
            }
            body.velocity = body.velocity - hit.normal*((1+restitution)*normal_speed);
            if (ball) {
                const float speed = std::hypot(body.velocity.x, body.velocity.y);
                if (speed > ball_speed_limit) body.velocity = body.velocity * (ball_speed_limit / speed);
            }
            body.grounded = rests;
        }
    }
    return wrapped;
}

float player_rate(const arena::Layout& layout, Vec2 p)
{
    for (const auto& b : layout.clouds)
        if (p.x >= b.left && p.x <= b.right && p.y >= b.bottom && p.y <= b.top) return .25f;
    return 1;
}

Vec2 held_ball_position(const arena::Layout& layout, const Body& ball, const Body& owner, bool left)
{
    const float direction = left ? -1.f : 1.f;
    const Vec2 target{owner.position.x + direction * (player_ball_half.x + ball.half.x + 1.f), owner.position.y};
    if (target.x - ball.half.x <= arena::field.left || target.x + ball.half.x >= arena::field.right ||
        target.y - ball.half.y <= arena::field.bottom || target.y + ball.half.y >= arena::field.top)
        return ball.position;
    for (const auto& p : layout.solids) {
        const arena::Box solid{p.left-ball.half.x, p.right+ball.half.x, p.bottom-ball.half.y, p.top+ball.half.y};
        if ((target.x >= solid.left && target.x <= solid.right && target.y >= solid.bottom && target.y <= solid.top) ||
            sweep_box(ball.position, target-ball.position, solid).time <= 1)
            return ball.position;
    }
    return target;
}

}

Match make_match(Mode mode, arena::MapId map)
{
    Match match{};
    match.map = map;
    const auto& layout = arena::layout(map);
    match.mode = mode;
    match.seat_count = mode == Mode::OneVsOne ? 2 : 4;
    for (int i = 0; i < match.seat_count; ++i) {
        const bool right = i >= match.seat_count / 2;
        const float x = i % (match.seat_count / 2) ? layout.spawn_inner : layout.spawn_outer;
        match.players[i] = {{right ? 320.f-x : x, arena::field.bottom+7}, {}, {5,7}, true};
        match.teams[i] = right ? Side::Right : Side::Left;
        match.facing_left[i] = right;
    }
    constexpr float ball_radius = 4.f;
    match.ball = {{layout.kickoff_x, layout.support_y + ball_radius},
                  {}, {ball_radius, ball_radius}, true};
    return match;
}

void reset_match(Match& match)
{
    match = make_match(match.mode, match.map);
}

void set_paused(Match& match, bool paused)
{
    if (match.paused != paused) clear_power_taps(match);
    match.paused = paused;
}

void clear_power_taps(Match& match)
{
    match.power_taps = {};
}

Vec2 power_aim_direction(const PowerAim& aim)
{
    constexpr int quarter = 30;
    const int t = aim.elapsed_ticks % (4 * quarter);
    const int slope = t < quarter ? t : t < 3 * quarter ? 2 * quarter - t : t - 4 * quarter;
    const float angle = slope * (std::numbers::pi_v<float> / (2 * quarter));
    const float forward = std::max(0.f, std::cos(angle));
    return {aim.left ? -forward : forward, std::sin(angle)};
}

TickEvents step(Match& match, const std::array<SeatAction, 4>& actions)
{
    TickEvents events;
    if (match.paused || match.phase == Phase::GameOver) return events;
    if (match.phase == Phase::Dissolving) {
        if (--match.dissolve_remaining == 0) {
            if (match.winner) {
                match.phase = Phase::GameOver;
            } else {
                const auto segments = match.segments;
                const auto charges = match.heat_charges;
                const auto scorer = match.last_scorer;
                const int consecutive = match.consecutive_goals;
                reset_match(match);
                match.segments = segments;
                match.heat_charges = charges;
                match.last_scorer = scorer;
                match.consecutive_goals = consecutive;
                events.push_back({EventKind::Kickoff});
            }
        }
        return events;
    }
    const auto& layout = arena::layout(match.map);
    auto& ball = match.ball;
    for (int i = 0; i < match.seat_count; ++i) {
        if (match.burn_ticks[i] > 0) --match.burn_ticks[i];
        if (match.side_dashes[i].remaining_ticks > 0) --match.side_dashes[i].remaining_ticks;
        for (const PowerEdge edge : actions[i].power_edges) {
            const bool aiming = match.power_aim && match.power_aim->seat == i;
            if (edge == PowerEdge::Press) {
                match.power_taps[i] = aiming || match.heat_charges[i] == HeatCharge::Ready;
            } else if (std::exchange(match.power_taps[i], false)) {
                if (aiming) {
                    ball.velocity = power_aim_direction(*match.power_aim) * ball_speed_limit;
                    ball.grounded = false;
                    match.power_aim.reset();
                    match.straight_power_shot = true;
                    match.exempt_shooter = i;
                    match.last_ball_touch = i;
                    events.push_back({EventKind::PowerLaunch, i, {}, ball.position});
                } else if (match.heat_charges[i] == HeatCharge::Ready) {
                    match.heat_charges[i] = HeatCharge::Spent;
                    match.burn_ticks[i] = power_burn_ticks;
                }
            }
        }
    }
    auto& streak = match.hit_streak;
    if (streak.quip_ticks > 0) --streak.quip_ticks;
    std::array<Vec2, 4> start{};
    std::array<bool, 4> discontinuous{};
    std::array<float, 4> rate{};
    for (int i = 0; i < match.seat_count; ++i) {
        Body& p = match.players[i];
        if (match.power_aim && match.power_aim->seat == i) continue;
        const float input = std::clamp(actions[i].horizontal, -1.f, 1.f);
        if (input != 0) match.facing_left[i] = input < 0;
        else if (actions[i].dash != 0) match.facing_left[i] = actions[i].dash < 0;
        const bool grounded = p.grounded;
        const float target = input*86;
        const float acceleration = (grounded ? 600 : 210)*tick_seconds;
        if (grounded || std::abs(p.velocity.x) < std::abs(target) || p.velocity.x*input < 0)
            p.velocity.x += std::clamp(target-p.velocity.x, -acceleration, acceleration);
        if (actions[i].dash != 0) {
            const float direction = actions[i].dash < 0 ? -1.f : 1.f;
            const float forward_speed = std::max(0.f, p.velocity.x * direction);
            p.velocity.x = direction * std::min(420.f, forward_speed + 170.f);
            match.side_dashes[i] = {actions[i].dash < 0 ? -1 : 1, dash_pop_ticks};
        }
        p.velocity.y -= 310*tick_seconds;
        if (actions[i].dive && !grounded) {
            p.velocity.y = std::max(-480.f, std::min(0.f, p.velocity.y) - 155.f);
            events.push_back({EventKind::Jump, i, {}, p.position});
        } else if (actions[i].jump) {
            p.velocity.x = std::clamp(p.velocity.x + input*27, -480.f, 480.f);
            p.velocity.y = std::min(480.f, std::max(0.f, p.velocity.y) + 103);
            events.push_back({EventKind::Jump, i, {}, p.position});
        }
        start[i] = p.position;
        rate[i] = player_rate(layout, p.position);
        discontinuous[i] = advance(layout, p, rate[i], i, events);
    }

    if (match.power_aim) {
        if (++match.power_aim->elapsed_ticks >= power_aim_ticks) {
            const int owner = match.power_aim->seat;
            match.power_taps[owner] = false;
            match.exempt_shooter = owner;
            match.power_aim.reset();
        }
        return events;
    }

    const bool ball_was_still = std::hypot(ball.velocity.x, ball.velocity.y) < 1.f;
    if (!match.straight_power_shot) {
        if (ball.grounded) ball.velocity.x *= .992f;
        ball.velocity.y -= ball_gravity*tick_seconds;
    }
    const Vec2 ball_start = ball.position;
    float goal_fraction = 1.f;
    const bool wrapped_ball = advance(layout, ball, 1, -1, events, &match.ball_momentum, &match.straight_power_shot, &goal_fraction);
    const bool goal = !events.empty() && events.back().kind == EventKind::GoalCrossing;
    const auto player_at_ball_end = [&](int seat) {
        const Vec2 end = match.players[seat].position;
        return (goal && !discontinuous[seat] ? start[seat] + (end - start[seat])*goal_fraction : end) + player_ball_center;
    };
    float catch_time = goal ? 1.f : 2.f;
    int catcher = -1;
    for (int i = 0; i < match.seat_count; ++i) {
        if (match.burn_ticks[i] <= 0 || match.exempt_shooter == i) continue;
        const Vec2 extent = player_ball_half + ball.half;
        const Vec2 relative = ball.position - player_at_ball_end(i);
        const auto overlaps = [&](Vec2 position) {
            return std::abs(position.x) <= extent.x && std::abs(position.y) <= extent.y;
        };
        if (wrapped_ball || discontinuous[i]) {
            if (overlaps(relative) && catch_time > 1.f) { catcher = i; catch_time = 1; }
        } else {
            const Vec2 initial = ball_start - (start[i] + player_ball_center);
            const Hit hit = sweep_box(initial, relative-initial, {-extent.x, extent.x, -extent.y, extent.y});
            const float time = overlaps(initial) ? 0.f : hit.time <= 1.f ? hit.time : overlaps(relative) ? 1.f : 2.f;
            if (time < catch_time) { catcher = i; catch_time = time; }
        }
    }
    if (catcher >= 0) {
        if (goal) events.pop_back();
        auto& owner = match.players[catcher];
        const bool left = match.facing_left[catcher];
        ball.position = held_ball_position(layout, ball, owner, left);
        ball.velocity = {};
        ball.grounded = false;
        owner.velocity = {};
        match.power_aim = PowerAim{catcher, left};
        match.burn_ticks[catcher] = 0;
        match.power_taps[catcher] = false;
        match.straight_power_shot = false;
        match.exempt_shooter.reset();
        match.ball_momentum = {};
        match.ball_contacts = {};
        match.last_ball_touch = catcher;
        events.push_back({EventKind::PowerCatch, catcher, {}, ball.position});
        return events;
    }
    struct PlayerContact {
        int seat;
        float time, closing;
        Vec2 face, extent;
        float offset_y;
        bool swept, overlaps;
    };
    std::optional<PlayerContact> contact;
    // Choose the first impact on the original trajectory, before changing the ball's velocity.
    // Seat order must not decide which player gets credit on a contested shot.
    for (int i = 0; i < match.seat_count; ++i) {
        const Body& p = match.players[i];
        const Vec2 extent = player_ball_half + ball.half;
        const Vec2 relative = ball.position - player_at_ball_end(i);
        const bool overlaps = std::abs(relative.x) <= extent.x && std::abs(relative.y) <= extent.y;
        if (match.exempt_shooter == i) {
            if (!overlaps) match.exempt_shooter.reset();
            continue;
        }
        const bool already_touching = match.ball_contacts[i];
        match.ball_contacts[i] = overlaps;
        if (already_touching) continue;
        const Vec2 initial = ball_start - (start[i] + player_ball_center);
        const Hit swept = discontinuous[i] || wrapped_ball ? Hit{} :
            sweep_box(initial, relative-initial, {-extent.x, extent.x, -extent.y, extent.y});
        const bool swept_hit = swept.time <= 1;
        const bool started_overlapping = !discontinuous[i] && !wrapped_ball &&
            std::abs(initial.x) <= extent.x && std::abs(initial.y) <= extent.y;
        if (!swept_hit && !overlaps && !started_overlapping) continue;
        const float time = swept_hit ? swept.time : started_overlapping ? 0.f : 1.f;
        if (goal && time >= 1.f) continue;
        const Vec2 at_hit = started_overlapping || swept_hit ? initial + (relative-initial)*time : relative;
        Vec2 face = swept.normal;
        if (!swept_hit) {
            if (std::abs(at_hit.y)/extent.y > std::abs(at_hit.x)/extent.x)
                face = {0, at_hit.y < 0 ? -1.f : 1.f};
            else
                face = {at_hit.x < 0 ? -1.f : at_hit.x > 0 ? 1.f : match.teams[i] == Side::Left ? 1.f : -1.f, 0};
        }
        const float closing = dot(p.velocity*rate[i] - ball.velocity, face);
        if (closing <= 0) continue;
        // Leave later impacts eligible to be checked again on the next tick's new path.
        match.ball_contacts[i] = false;
        if (!contact || time < contact->time || (time == contact->time && closing > contact->closing))
            contact = PlayerContact{i, time, closing, face, extent, at_hit.y, swept_hit, overlaps};
    }

    if (goal && !contact) {
        ball.velocity = {};
        streak = {};
        match.defending = events.back().side;
        if (match.last_ball_touch && match.teams[*match.last_ball_touch] != match.defending) {
            const int scorer = *match.last_ball_touch;
            match.consecutive_goals = match.last_scorer == scorer ? match.consecutive_goals + 1 : 1;
            match.last_scorer = scorer;
            if (match.consecutive_goals >= 2 && match.heat_charges[scorer] == HeatCharge::Locked)
                match.heat_charges[scorer] = HeatCharge::Ready;
        } else {
            match.consecutive_goals = 0;
            match.last_scorer.reset();
        }
        match.burn_ticks = {};
        clear_power_taps(match);
        match.straight_power_shot = false;
        match.exempt_shooter.reset();
        const bool right = match.defending == Side::Right;
        if (--match.segments[right] == 0) match.winner = right ? Side::Left : Side::Right;
        match.phase = Phase::Dissolving;
        match.dissolve_remaining = goal_sequence_ticks(match.winner.has_value());
        for (int i = 0; i < match.seat_count; ++i)
            if (match.teams[i] == match.defending)
                events.push_back({EventKind::Death, i, match.defending, match.players[i].position});
        return events;
    }


    if (contact) {
        const int i = contact->seat;
        const auto& p = match.players[i];
        const auto face = contact->face, extent = contact->extent;
        if (goal) {
            // The player changed the ball's path before it reached the line.
            events.pop_back();
            ball.position = ball_start + (ball.position - ball_start)*contact->time + face*slop;
        }
        const float closing = contact->closing;
        match.last_ball_touch = i;
        match.straight_power_shot = false;
        auto& momentum = match.ball_momentum;
        const float incoming_speed = std::hypot(ball.velocity.x, ball.velocity.y);
        const bool builds_momentum = momentum.hits < max_momentum_hits;
        if (builds_momentum) ++momentum.hits;
        const float boost = 1 + .16f * (momentum.hits - 1);
        auto& dash = match.side_dashes[i];
        const bool vertical_pop = ball_was_still && ball.grounded && dash.remaining_ticks > 0 &&
            face.x * dash.direction >= .75f && p.velocity.x * dash.direction > 0;
        if (vertical_pop) {
            // Account for gravity being applied before position integration each tick.
            static const float launch_y = std::sqrt(2*ball_gravity*dash_pop_height) + ball_gravity*tick_seconds/2;
            ball.velocity = {0, launch_y};
            ball.grounded = false;
            dash = {};
            match.exempt_shooter = i;
        } else {
            Vec2 direction = face;
            const float off_waist = std::max(0.f, std::abs(contact->offset_y) - 2.f);
            if (face.x != 0 && off_waist > 0) {
                // Tilt side impacts toward the head or feet as they move away from the waist.
                const float slope = std::copysign(.025f * off_waist*off_waist, contact->offset_y);
                direction = Vec2{face.x, slope} * (1/std::hypot(1.f, slope));
            }
            ball.velocity = ball.velocity + direction*(closing*1.3f*boost);
            if (face.x != 0 && off_waist == 0) ball.velocity.y = 0;
            const float launched_speed = std::hypot(ball.velocity.x, ball.velocity.y);
            // A redirect may otherwise lose speed from the incoming direction.
            const float carried_speed = builds_momentum && momentum.hits > 1 ? incoming_speed + 8.f : 0.f;
            const float target_speed = std::min(ball_speed_limit, std::max(launched_speed, carried_speed));
            if (launched_speed > slop) ball.velocity = ball.velocity * (target_speed / launched_speed);
            if (ball.velocity.y > 0) ball.grounded = false;
            if (!goal && contact->swept && contact->overlaps) {
                const auto center = p.position + player_ball_center;
                if (face.x != 0) ball.position.x = center.x + face.x*(extent.x+slop);
                else ball.position.y = center.y + face.y*(extent.y+slop);
                ball.position.x = std::clamp(ball.position.x, arena::field.left+ball.half.x, arena::field.right-ball.half.x);
                ball.position.y = std::clamp(ball.position.y, arena::field.bottom+ball.half.y, arena::field.top-ball.half.y);
            }
        }
        if (streak.hitter != i) {
            streak.hitter = i;
            streak.count = 0;
        }
        if (++streak.count == 3) {
            streak.speaker = i;
            streak.quip_ticks = quip_duration_ticks;
            streak.count = 0;
        }
        events.push_back({EventKind::Impact, i, {}, ball.position});
        match.ball_contacts[i] = !vertical_pop;
    }
    return events;
}

}
