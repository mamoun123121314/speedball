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

enum class Boundary { Solid, SideWall, Portal, Goal };
struct Hit { float time{2}; Vec2 normal{}; Boundary boundary{}; };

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

bool advance(Body& body, float rate, int seat, TickEvents& events, BallMomentum* momentum = nullptr,
             bool* straight_shot = nullptr)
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
            if (horizontal && edge.x - body.half.x >= arena::portal_left && edge.x + body.half.x <= arena::portal_right)
                boundary = Boundary::Portal;
            if (!horizontal && ball && edge.y - body.half.y >= arena::goal_bottom && edge.y + body.half.y <= arena::goal_top)
                boundary = Boundary::Goal;
            hit = {t, normal, boundary};
        };
        check_wall(p.x - body.half.x - arena::field.left, -d.x, {1,0}, false);
        check_wall(arena::field.right - p.x - body.half.x, d.x, {-1,0}, false);
        check_wall(p.y - body.half.y - arena::field.bottom, -d.y, {0,1}, true);
        check_wall(arena::field.top - p.y - body.half.y, d.y, {0,-1}, true);
        for (const auto& b : arena::platforms) {
            const auto platform = sweep_box(p, d, {b.left-body.half.x, b.right+body.half.x,
                                                   b.bottom-body.half.y, b.top+body.half.y});
            if (platform.time < hit.time) hit = platform;
        }
        if (hit.time > 1) {
            body.position = p+d;
            break;
        }
        body.position = p + d*hit.time;
        remaining *= 1-hit.time;
        if (hit.boundary == Boundary::Portal) {
            body.position.y = hit.normal.y > 0 ? arena::field.top-body.half.y-slop : arena::field.bottom+body.half.y+slop;
            events.push_back({EventKind::Wrap, seat, {}, body.position});
            wrapped = true;
        } else if (hit.boundary == Boundary::Goal) {
            events.push_back({EventKind::GoalCrossing, seat, hit.normal.x > 0 ? Side::Left : Side::Right, body.position});
            body.velocity = {};
            return true;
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

float player_rate(Vec2 p)
{
    for (const auto& b : arena::smog)
        if (p.x >= b.left && p.x <= b.right && p.y >= b.bottom && p.y <= b.top) return .25f;
    return 1;
}

Vec2 held_ball_position(const Body& ball, const Body& owner, bool left)
{
    const float direction = left ? -1.f : 1.f;
    const Vec2 target{owner.position.x + direction * (owner.half.x + ball.half.x + 1.f), owner.position.y};
    if (target.x - ball.half.x <= arena::field.left || target.x + ball.half.x >= arena::field.right ||
        target.y - ball.half.y <= arena::field.bottom || target.y + ball.half.y >= arena::field.top)
        return ball.position;
    for (const auto& p : arena::platforms) {
        const arena::Box solid{p.left-ball.half.x, p.right+ball.half.x, p.bottom-ball.half.y, p.top+ball.half.y};
        if ((target.x >= solid.left && target.x <= solid.right && target.y >= solid.bottom && target.y <= solid.top) ||
            sweep_box(ball.position, target-ball.position, solid).time <= 1)
            return ball.position;
    }
    return target;
}

}

Match make_match(Mode mode)
{
    Match match{};
    match.mode = mode;
    match.seat_count = mode == Mode::OneVsOne ? 2 : 4;
    for (int i = 0; i < match.seat_count; ++i) {
        const bool right = i >= match.seat_count / 2;
        const float x = (i % (match.seat_count / 2)) * 23.f;
        match.players[i] = {{right ? 250.f-x : 70.f+x, arena::field.bottom+7}, {}, {5,7}, true};
        match.teams[i] = right ? Side::Right : Side::Left;
        match.facing_left[i] = right;
    }
    const auto& platform = arena::platforms.front();
    constexpr float ball_radius = 4.f;
    match.ball = {{(platform.left + platform.right) / 2, platform.top + ball_radius},
                  {}, {ball_radius, ball_radius}, true};
    return match;
}

void reset_match(Match& match)
{
    match = make_match(match.mode);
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
    auto& ball = match.ball;
    for (int i = 0; i < match.seat_count; ++i) {
        if (match.burn_ticks[i] > 0) --match.burn_ticks[i];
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
        rate[i] = player_rate(p.position);
        discontinuous[i] = advance(p, rate[i], i, events);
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

    if (!match.straight_power_shot) {
        if (ball.grounded) ball.velocity.x *= .992f;
        ball.velocity.y -= 224*tick_seconds;
    }
    const Vec2 ball_start = ball.position;
    const bool discontinuous_ball = advance(ball, 1, -1, events, &match.ball_momentum, &match.straight_power_shot);
    const bool goal = !events.empty() && events.back().kind == EventKind::GoalCrossing;
    const bool wrapped_ball = discontinuous_ball && (!goal || std::ranges::any_of(events, [](const MatchEvent& event) {
        return event.kind == EventKind::Wrap && event.seat < 0;
    }));
    float catch_time = goal ? 1.f : 2.f;
    int catcher = -1;
    for (int i = 0; i < match.seat_count; ++i) {
        if (match.burn_ticks[i] <= 0 || match.exempt_shooter == i) continue;
        const auto& p = match.players[i];
        const Vec2 extent = p.half + ball.half;
        const Vec2 relative = ball.position - p.position;
        const auto overlaps = [&](Vec2 position) {
            return std::abs(position.x) <= extent.x && std::abs(position.y) <= extent.y;
        };
        if (wrapped_ball || discontinuous[i]) {
            if (overlaps(relative) && catch_time > 1.f) { catcher = i; catch_time = 1; }
        } else {
            const Vec2 initial = ball_start - start[i];
            const Hit hit = sweep_box(initial, relative-initial, {-extent.x, extent.x, -extent.y, extent.y});
            const float time = overlaps(initial) ? 0.f : hit.time <= 1.f ? hit.time : overlaps(relative) ? 1.f : 2.f;
            if (time < catch_time) { catcher = i; catch_time = time; }
        }
    }
    if (catcher >= 0) {
        if (goal) events.pop_back();
        auto& owner = match.players[catcher];
        const bool left = match.facing_left[catcher];
        ball.position = held_ball_position(ball, owner, left);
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
    if (goal) {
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

    for (int i = 0; i < match.seat_count; ++i) {
        const Body& p = match.players[i];
        const Vec2 extent = p.half + ball.half;
        const Vec2 relative = ball.position - p.position;
        const bool overlaps = std::abs(relative.x) <= extent.x && std::abs(relative.y) <= extent.y;
        if (match.exempt_shooter == i) {
            if (!overlaps) match.exempt_shooter.reset();
            continue;
        }
        const Vec2 initial = ball_start - start[i];
        const Hit swept = discontinuous[i] || discontinuous_ball ? Hit{} :
            sweep_box(initial, relative-initial, {-extent.x, extent.x, -extent.y, extent.y});
        if ((overlaps || swept.time <= 1) && !match.ball_contacts[i]) {
            Vec2 normal = swept.normal;
            if (swept.time > 1) {
                const float length = std::hypot(relative.x, relative.y);
                normal = length > slop ? relative*(1/length) : Vec2{match.teams[i] == Side::Left ? 1.f : -1.f, 0};
            }
            const float closing = dot(p.velocity*rate[i] - ball.velocity, normal);
            if (closing > 0) {
                match.last_ball_touch = i;
                match.straight_power_shot = false;
                auto& momentum = match.ball_momentum;
                const float incoming_speed = std::hypot(ball.velocity.x, ball.velocity.y);
                const bool builds_momentum = momentum.hits < max_momentum_hits;
                if (builds_momentum) ++momentum.hits;
                const float boost = 1 + .16f * (momentum.hits - 1);
                const Vec2 impulse = normal*(closing*1.3f*boost);
                ball.velocity = ball.velocity + impulse;
                // Give shallow hits an arcade-style lift without reversing a top-down hit.
                if (normal.y > -.25f) {
                    static const float lift = std::tan(1.15f * std::atan(.24f));
                    ball.velocity.y = std::max(ball.velocity.y, std::abs(impulse.x)*lift);
                }
                const float launched_speed = std::hypot(ball.velocity.x, ball.velocity.y);
                // A redirect may otherwise lose speed from the incoming direction.
                const float carried_speed = builds_momentum && momentum.hits > 1 ? incoming_speed + 8.f : 0.f;
                const float target_speed = std::min(ball_speed_limit, std::max(launched_speed, carried_speed));
                if (launched_speed > slop) ball.velocity = ball.velocity * (target_speed / launched_speed);
                if (ball.velocity.y > 0) ball.grounded = false;
                if (swept.time <= 1 && overlaps) {
                    if (normal.x != 0) ball.position.x = p.position.x + normal.x*(extent.x+slop);
                    else ball.position.y = p.position.y + normal.y*(extent.y+slop);
                    ball.position.x = std::clamp(ball.position.x, arena::field.left+ball.half.x, arena::field.right-ball.half.x);
                    ball.position.y = std::clamp(ball.position.y, arena::field.bottom+ball.half.y, arena::field.top-ball.half.y);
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
                match.ball_contacts[i] = true;
                continue;
            }
        }
        match.ball_contacts[i] = overlaps;
    }
    return events;
}

}
