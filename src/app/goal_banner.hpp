#pragma once

#include "match/match.hpp"

#include <random>
#include <string_view>

namespace speedball {

// Keep this order aligned with the sprite pack.
enum class Character { Layne, Scott, Kurt, Chris };
using Roster = std::array<Character, 4>;
inline constexpr std::array<std::string_view, 4> character_names{"Layne", "Scott", "Kurt", "Chris"};


struct GoalQuote {
    std::string_view text;
    bool rose{};
};

inline std::optional<GoalQuote> pick_goal_quote(const Match& match, const Roster& roster, Side defending, std::mt19937& rng)
{
    constexpr std::array<GoalQuote, 4> quotes{{
        {"Why did it have\nto be this way?"},
        {"I am smellin like the\nrose that somebody gave\nme cause Im dead and\nbloated", true},
        {"I will never follow you\nI will never bother you\nNever speak a word again"},
        {"The day I tried to win,\nI wallowed in blood\nand mud"},
    }};
    std::array<Character, 2> defenders{};
    int count = 0;
    for (int i = 0; i < match.seat_count && count < 2; ++i)
        if (match.teams[i] == defending) defenders[count++] = roster[i];
    if (count == 0) return std::nullopt;
    const int selection = count == 1 ? 0 : std::binomial_distribution<int>(1, .5)(rng);
    return quotes[static_cast<std::size_t>(defenders[selection])];
}

}
