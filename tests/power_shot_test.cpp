#include "match/match_clock.hpp"

#include <algorithm>
#include <cmath>
#include <gtest/gtest.h>

namespace speedball {
namespace {
using Actions = std::array<SeatAction, 4>;

Actions power(int seat, std::initializer_list<PowerEdge> edges)
{
    Actions actions{};
    actions[seat].power_edges = edges;
    return actions;
}

void score(Match& match, Side defending, std::optional<int> toucher)
{
    match.last_ball_touch = toucher;
    const bool left = defending == Side::Left;
    match.ball = {{left ? 16.f : 303.f, 71}, {left ? -700.f : 700.f, 0}, {4,4}};
    step(match, {});
    ASSERT_EQ(match.phase, Phase::Dissolving);
    const int total = match.dissolve_remaining;
    for (int i = 0; i < total; ++i) step(match, {});
}

TickEvents touch(Match& match, const Actions& actions = {})
{
    match.players[0] = {{130, 82}, {70, 0}, {5,7}};
    match.ball = {{139, 82}, {}, {4,4}};
    return step(match, actions);
}

TEST(PowerShotCredit, CreditsNormalTouchesAndConsecutiveGoalsToOneSeat)
{
    auto match = make_match(Mode::TwoVsTwo);
    touch(match);
    EXPECT_EQ(match.last_ball_touch, 0);
    score(match, Side::Right, match.last_ball_touch);
    EXPECT_EQ(match.last_scorer, 0);
    EXPECT_FALSE(match.last_ball_touch);
    EXPECT_EQ(match.heat_charges[0], HeatCharge::Locked);
    score(match, Side::Right, 0);
    EXPECT_EQ(match.consecutive_goals, 2);
    EXPECT_EQ(match.heat_charges[0], HeatCharge::Ready);
    for (int i = 1; i < 4; ++i) EXPECT_EQ(match.heat_charges[i], HeatCharge::Locked);
    score(match, Side::Left, 2);
    EXPECT_EQ(match.heat_charges[0], HeatCharge::Ready);
    reset_match(match);
    EXPECT_EQ(match.heat_charges[0], HeatCharge::Locked);
}

TEST(PowerShotCredit, EarlierTouchInAContestedShotEarnsHeatOnEitherSide)
{
    for (const Mode mode : {Mode::OneVsOne, Mode::TwoVsTwo}) {
        for (const bool green : {true, false}) {
            SCOPED_TRACE(green ? "Green attacks left" : "Purple attacks right");
            auto match = make_match(mode);
            const int right_seat = match.seat_count / 2;
            const int striker = green ? right_seat : 0;
            const int defender = green ? 0 : right_seat;
            const auto mirrored = [green](Body body) {
                if (!green) {
                    body.position.x = arena::field.left + arena::field.right - body.position.x;
                    body.velocity.x *= -1;
                }
                return body;
            };
            for (int goal = 1; goal <= 2; ++goal) {
                match.ball = mirrored({{46.44f,65.44f}, {-137.60f,13.27f}, {4,4}});
                match.players[striker] = mirrored({{58.41f,66.04f}, {-257.06f,-42.91f}, {5,7}});
                match.players[defender] = mirrored({{61.95f,74.49f}, {-410.18f,98.83f}, {5,7}});
                step(match, {});
                EXPECT_EQ(match.last_ball_touch, striker);
                // Isolate the credit from the contested tick; let normal ball physics score the goal.
                for (int i = 0; i < match.seat_count; ++i)
                    match.players[i] = {{130.f + 20.f*i, 25}, {}, {5,7}};
                for (int i = 0; i < 60 && match.phase == Phase::Playing; ++i) step(match, {});
                ASSERT_EQ(match.phase, Phase::Dissolving);
                EXPECT_EQ(match.segments[green ? 0 : 1], 3-goal);
                EXPECT_EQ(match.last_scorer, striker);
                const int wait = match.dissolve_remaining;
                for (int i = 0; i < wait; ++i) step(match, {});
            }
            EXPECT_EQ(match.heat_charges[striker], HeatCharge::Ready);
            EXPECT_EQ(match.heat_charges[defender], HeatCharge::Locked);
            step(match, power(striker, {PowerEdge::Press, PowerEdge::Release}));
            EXPECT_EQ(match.heat_charges[striker], HeatCharge::Spent);
            EXPECT_EQ(match.burn_ticks[striker], power_burn_ticks);
        }
    }
}

TEST(PowerShotCredit, TouchBeforeGoalLineCountsForBothSides)
{
    for (const bool green : {false, true}) {
        SCOPED_TRACE(green ? "Green scored" : "Purple scored");
        auto match = make_match(Mode::OneVsOne);
        const int shooter = green ? 1 : 0;
        const float direction = green ? -1.f : 1.f;
        for (int goal = 1; goal <= 2; ++goal) {
            match.ball = {{green ? 11.9f : 307.1f,71}, {direction*60,0}, {4,4}};
            match.players[shooter] = {{green ? 23.2f : 295.8f,66}, {direction*480,0}, {5,7}};
            const auto first = step(match, {});
            EXPECT_EQ(std::ranges::count(first, EventKind::Impact, &MatchEvent::kind), 1);
            EXPECT_EQ(match.last_ball_touch, shooter);
            EXPECT_EQ(match.phase, Phase::Playing);
            for (int i = 0; i < 4 && match.phase == Phase::Playing; ++i) step(match, {});
            ASSERT_EQ(match.phase, Phase::Dissolving);
            EXPECT_EQ(match.last_scorer, shooter);
            const int wait = match.dissolve_remaining;
            for (int i = 0; i < wait; ++i) step(match, {});
        }
        EXPECT_EQ(match.heat_charges[shooter], HeatCharge::Ready);
        step(match, power(shooter, {PowerEdge::Press, PowerEdge::Release}));
        EXPECT_EQ(match.burn_ticks[shooter], power_burn_ticks);
    }
}

TEST(PowerShotCredit, DefenderCanRedirectAnUnscoredBallBeforeTheLine)
{
    auto match = make_match(Mode::OneVsOne);
    match.players[0] = {{13,66}, {}, {5,7}};
    match.ball = {{25,71}, {-1000,0}, {4,4}};
    const auto events = step(match, {});
    EXPECT_EQ(std::ranges::count(events, EventKind::Impact, &MatchEvent::kind), 1);
    EXPECT_EQ(match.phase, Phase::Playing);
    EXPECT_GT(match.ball.velocity.x, 0);
    EXPECT_EQ(match.segments[0], 3);
}

TEST(PowerShotCredit, DefenderSavesBeforeOrbAndGoal)
{
    auto match = make_match(Mode::OneVsOne);
    match.players[0] = {{13,66}, {}, {5,7}};
    match.ball = {{25,71}, {-1000,0}, {4,4}};
    match.jump_orbs.push_back({{15,84}, Side::Right});
    const auto events = step(match, {});
    EXPECT_EQ(std::ranges::count(events, EventKind::Impact, &MatchEvent::kind), 1);
    EXPECT_EQ(std::ranges::count(events, EventKind::OrbDeflection, &MatchEvent::kind), 0);
    EXPECT_EQ(match.phase, Phase::Playing);
    EXPECT_EQ(match.last_ball_touch, 0);
    EXPECT_EQ(match.jump_orbs.size(), 1u);
}

TEST(PowerShotCredit, EarlierOrbDoesNotCreditAPlayerBehindIt)
{
    auto match = make_match(Mode::OneVsOne);
    match.players[0] = {{13,66}, {}, {5,7}};
    match.ball = {{35,71}, {-720,0}, {4,4}};
    match.straight_power_shot = true;
    match.jump_orbs.push_back({{16,71}, Side::Left});
    const auto events = step(match, {});
    EXPECT_EQ(std::ranges::count(events, EventKind::OrbDeflection, &MatchEvent::kind), 1);
    EXPECT_EQ(std::ranges::count(events, EventKind::Impact, &MatchEvent::kind), 0);
    EXPECT_FALSE(match.last_ball_touch);
    EXPECT_GT(match.ball.velocity.x, 0);
}

TEST(PowerShot, OrbOnlyDeflectsAfterRelease)
{
    auto match = make_match(Mode::OneVsOne);
    match.power_aim = PowerAim{0, false};
    match.ball = {{132,90}, {}, {4,4}};
    match.jump_orbs.push_back({{150,90}, Side::Left});
    step(match, {});
    ASSERT_TRUE(match.power_aim);
    ASSERT_EQ(match.jump_orbs.size(), 1u);
    const auto events = step(match, power(0, {PowerEdge::Press, PowerEdge::Release}));
    EXPECT_FALSE(match.power_aim);
    EXPECT_EQ(std::ranges::count(events, EventKind::OrbDeflection, &MatchEvent::kind), 1);
    EXPECT_EQ(match.last_ball_touch, 0);
    EXPECT_LT(match.ball.velocity.x, 0);
}

TEST(PowerShotCredit, TeammateOwnGoalsAndUntouchedGoalsDoNotContinueStreak)
{
    auto match = make_match(Mode::TwoVsTwo);
    score(match, Side::Right, 0);
    score(match, Side::Right, 1);
    EXPECT_EQ(match.last_scorer, 1);
    EXPECT_EQ(match.consecutive_goals, 1);
    EXPECT_EQ(match.heat_charges[0], HeatCharge::Locked);
    EXPECT_EQ(match.heat_charges[1], HeatCharge::Locked);
    for (const auto own_or_none : {std::optional{0}, std::optional<int>{}}) {
        const int before = match.segments[0];
        score(match, Side::Left, own_or_none);
        EXPECT_EQ(match.segments[0], before - 1);
        EXPECT_FALSE(match.last_scorer);
        EXPECT_EQ(match.consecutive_goals, 0);
    }
}

TEST(PowerShot, IgnitionRequiresATapAndFizzleDoesNotRefund)
{
    auto match = make_match(Mode::OneVsOne);
    match.heat_charges[0] = HeatCharge::Ready;
    step(match, power(0, {PowerEdge::Release}));
    EXPECT_EQ(match.burn_ticks[0], 0);
    step(match, power(0, {PowerEdge::Press}));
    EXPECT_EQ(match.burn_ticks[0], 0);
    step(match, power(0, {PowerEdge::Release}));
    EXPECT_EQ(match.heat_charges[0], HeatCharge::Spent);
    EXPECT_EQ(match.burn_ticks[0], 300);
    for (int i = 0; i < 299; ++i) step(match, {});
    EXPECT_EQ(match.burn_ticks[0], 1);
    step(match, {});
    EXPECT_EQ(match.burn_ticks[0], 0);
    step(match, power(0, {PowerEdge::Press, PowerEdge::Release}));
    EXPECT_EQ(match.burn_ticks[0], 0);
    EXPECT_EQ(match.heat_charges[0], HeatCharge::Spent);
    score(match, Side::Right, 0);
    score(match, Side::Right, 0);
    EXPECT_EQ(match.heat_charges[0], HeatCharge::Spent);
}

TEST(PowerShot, HoldsOnlyOwnerAndBallUntilFreshTapOrTimeout)
{
    auto match = make_match(Mode::OneVsOne);
    match.heat_charges[0] = HeatCharge::Ready;
    step(match, power(0, {PowerEdge::Press, PowerEdge::Release}));
    const auto events = touch(match, power(0, {PowerEdge::Press}));
    ASSERT_TRUE(match.power_aim);
    EXPECT_EQ(std::ranges::count(events, EventKind::PowerCatch, &MatchEvent::kind), 1);
    const Vec2 player = match.players[0].position, ball = match.ball.position;
    Actions actions = power(0, {PowerEdge::Release});
    actions[0].jump = true;
    match.players[1].position = {ball.x, ball.y};
    const float intruder_start = match.players[1].position.x;
    actions[1].horizontal = -1;
    const auto waiting = step(match, actions);
    EXPECT_EQ(std::ranges::count(waiting, EventKind::Impact, &MatchEvent::kind), 0);
    ASSERT_TRUE(match.power_aim);
    EXPECT_FLOAT_EQ(match.players[0].position.y, player.y);
    EXPECT_FLOAT_EQ(match.ball.position.x, ball.x);
    EXPECT_FLOAT_EQ(match.ball.position.y, ball.y);
    EXPECT_LT(match.players[1].position.x, intruder_start);

    for (int i = 1; i < 599; ++i) step(match, {});
    ASSERT_TRUE(match.power_aim);
    step(match, {});
    EXPECT_FALSE(match.power_aim);
    EXPECT_FLOAT_EQ(match.ball.velocity.x, 0);
    EXPECT_FLOAT_EQ(match.ball.velocity.y, 0);
    step(match, {});
    EXPECT_LT(match.ball.velocity.y, 0);
}

TEST(PowerShot, SweepMirrorsFacingAndShotStaysStraightUntilWall)
{
    for (const bool left : {false, true}) {
        PowerAim aim{0, left};
        EXPECT_NEAR(power_aim_direction(aim).x, left ? -1 : 1, .001);
        aim.elapsed_ticks = 30;
        EXPECT_NEAR(power_aim_direction(aim).x, 0, .001);
        EXPECT_NEAR(power_aim_direction(aim).y, 1, .001);
        aim.elapsed_ticks = 90;
        EXPECT_NEAR(power_aim_direction(aim).y, -1, .001);
    }
    auto match = make_match(Mode::OneVsOne);
    match.heat_charges[0] = HeatCharge::Ready;
    step(match, power(0, {PowerEdge::Press, PowerEdge::Release}));
    touch(match);
    ASSERT_TRUE(match.power_aim);
    const auto direction = power_aim_direction(*match.power_aim);
    const auto events = step(match, power(0, {PowerEdge::Press, PowerEdge::Release}));
    EXPECT_FALSE(match.power_aim);
    EXPECT_EQ(std::ranges::count(events, EventKind::PowerLaunch, &MatchEvent::kind), 1);
    EXPECT_EQ(std::ranges::count(events, EventKind::Impact, &MatchEvent::kind), 0);
    EXPECT_NEAR(match.ball.velocity.x, direction.x * ball_speed_limit, .001);
    EXPECT_NEAR(match.ball.velocity.y, direction.y * ball_speed_limit, .001);
    step(match, {});
    EXPECT_NEAR(match.ball.velocity.y, direction.y * ball_speed_limit, .001);
    match.ball.position = {300, 145};
    step(match, {});
    EXPECT_LT(match.ball.velocity.x, 0);
    const float y = match.ball.velocity.y;
    step(match, {});
    EXPECT_LT(match.ball.velocity.y, y);
}

TEST(PowerShot, PortalPreservesStraightTravelAndShotScoresForItsOwner)
{
    auto match = make_match(Mode::OneVsOne);
    match.players[0].position = {150, 137};
    match.power_aim = PowerAim{0, false, 30};
    match.ball = {{160, 160}, {}, {4,4}};
    const auto wrapped = step(match, power(0, {PowerEdge::Press, PowerEdge::Release}));
    EXPECT_TRUE(match.straight_power_shot);
    EXPECT_EQ(match.last_ball_touch, 0);
    EXPECT_EQ(std::ranges::count(wrapped, EventKind::Wrap, &MatchEvent::kind), 1);
    EXPECT_FLOAT_EQ(match.ball.velocity.y, ball_speed_limit);

    match.power_aim = PowerAim{0, false};
    match.ball = {{300, 71}, {}, {4,4}};
    const auto goal = step(match, power(0, {PowerEdge::Press, PowerEdge::Release}));
    EXPECT_EQ(std::ranges::count(goal, EventKind::GoalCrossing, &MatchEvent::kind), 1);
    EXPECT_EQ(match.last_scorer, 0);
    EXPECT_EQ(match.segments[1], 2);
}

TEST(PowerShot, CaptureNearWallStopsShortOfTheBoundary)
{
    auto match = make_match(Mode::OneVsOne);
    match.burn_ticks[0] = 200;
    match.players[0] = {{arena::field.right - 7, 145}, {}, {5,7}};
    match.ball = {{arena::field.right - 15, 145}, {120,0}, {4,4}};
    step(match, {});
    ASSERT_TRUE(match.power_aim);
    EXPECT_LE(match.ball.position.x + match.ball.half.x, arena::field.right);
    step(match, power(0, {PowerEdge::Press, PowerEdge::Release}));
    EXPECT_LE(match.ball.position.x + match.ball.half.x, arena::field.right);
}

TEST(PowerShot, AnotherPlayerEndsStraightTravelAndTakesCredit)
{
    auto match = make_match(Mode::OneVsOne);
    match.power_aim = PowerAim{0, false};
    match.ball = {{120, 80}, {}, {4,4}};
    match.players[1].position = {137, 80};
    const auto events = step(match, power(0, {PowerEdge::Press, PowerEdge::Release}));
    EXPECT_EQ(std::ranges::count(events, EventKind::Impact, &MatchEvent::kind), 1);
    EXPECT_FALSE(match.straight_power_shot);
    EXPECT_EQ(match.last_ball_touch, 1);
}

TEST(PowerShotInput, BufferedTapsAndPauseDoNotAccidentallyLaunch)
{
    auto match = make_match(Mode::OneVsOne);
    MatchClock clock;
    match.heat_charges[0] = HeatCharge::Ready;
    clock.advance(match, 0, power(0, {PowerEdge::Press}));
    clock.advance(match, 2 * tick_seconds, power(0, {PowerEdge::Release}));
    ASSERT_EQ(match.heat_charges[0], HeatCharge::Spent);
    touch(match);
    ASSERT_TRUE(match.power_aim);
    clock.advance(match, tick_seconds, power(0, {PowerEdge::Press}));
    const int before = match.power_aim->elapsed_ticks;
    clock.pause(match, true);
    clock.advance(match, .1, power(0, {PowerEdge::Release}));
    ASSERT_EQ(match.power_aim->elapsed_ticks, before);
    clock.pause(match, false);
    clock.advance(match, tick_seconds, power(0, {PowerEdge::Release}));
    ASSERT_TRUE(match.power_aim);
    clock.advance(match, tick_seconds, power(0, {PowerEdge::Press, PowerEdge::Release}));
    EXPECT_FALSE(match.power_aim);
}
}
}
