#include "app/goal_banner.hpp"

#include <algorithm>
#include <gtest/gtest.h>

namespace speedball {
namespace {
TEST(GoalBanner, UsesEveryCharactersLineAndOnlyScottGetsARose)
{
    const auto check = [](Character character, std::string_view expected, bool rose) {
        std::mt19937 rng(42);
        auto match = make_match(Mode::OneVsOne);
        const std::array roster{Character::Layne, character, Character::Kurt, Character::Chris};
        const auto quote = pick_goal_quote(match, roster, Side::Right, rng);
        ASSERT_TRUE(quote);
        std::string text(quote->text);
        std::ranges::replace(text, '\n', ' ');
        EXPECT_EQ(text, expected);
        EXPECT_EQ(quote->rose, rose);
    };
    check(Character::Layne, "Why did it have to be this way?", false);
    check(Character::Scott, "I am smellin like the rose that somebody gave me cause Im dead and bloated", true);
    check(Character::Chris, "The day I tried to win, I wallowed in blood and mud", false);
    check(Character::Kurt, "I will never follow you I will never bother you Never speak a word again", false);
}

TEST(GoalBanner, TwoDefendersEachHaveAnEqualChance)
{
    const auto match = make_match(Mode::TwoVsTwo);
    const std::array roster{Character::Layne, Character::Scott, Character::Kurt, Character::Chris};
    std::mt19937 rng(42);
    int roses = 0;
    for (int i = 0; i < 512; ++i) {
        const auto quote = pick_goal_quote(match, roster, Side::Left, rng);
        ASSERT_TRUE(quote);
        EXPECT_TRUE(quote->rose || quote->text.starts_with("Why did"));
        roses += quote->rose;
    }
    EXPECT_NEAR(roses, 256, 45);
}
}
}
