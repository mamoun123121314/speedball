#pragma once

#include "match/match.hpp"

namespace speedball {

struct MatchClock {
    double remainder{};
    std::array<bool, 4> pending_jump{};
    std::array<bool, 4> pending_dive{};
    std::array<int, 4> pending_dash{};
    std::array<std::vector<PowerEdge>, 4> pending_power;
    std::optional<Match> previous;
    TickEvents advance(Match& match, double seconds, std::array<SeatAction, 4> actions);
    void pause(Match& match, bool paused);
};

}
