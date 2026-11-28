#pragma once

#include "app/goal_banner.hpp"
#include "platform/input.hpp"

namespace speedball {

enum class MenuAction { Left, Right, Up, Down, Confirm, Back, Start, Disconnected };
struct LobbySeat {
    std::optional<InputId> input;
    std::optional<Side> team;
    Side cursor_team{};
    Character character{};
    bool locked{};
    std::string_view status;
};
struct LobbyState { bool title{true}; Mode mode{}; std::array<LobbySeat, 4> seats{}; };
struct LineupSeat { InputId input; int player{}; Side team{}; Character character{}; };
struct Lineup { Mode mode{}; std::array<LineupSeat, 4> seats{}; };

bool ready(const LobbyState& lobby);
std::optional<Lineup> handle_menu(LobbyState& lobby, InputId input, MenuAction action);

}
