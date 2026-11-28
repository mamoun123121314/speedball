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
    arena::MapId vote{};
    bool vote_locked{};
};
struct LobbyState { bool title{true}; Mode mode{}; std::array<LobbySeat, 4> seats{}; bool voting{}; std::optional<arena::MapId> winner; };
struct LineupSeat { InputId input; int player{}; Side team{}; Character character{}; };
struct Lineup { Mode mode{}; std::array<LineupSeat, 4> seats{}; arena::MapId map{}; };

std::vector<arena::MapId> vote_leaders(const LobbyState& lobby);
bool ready(const LobbyState& lobby);
std::optional<Lineup> handle_menu(LobbyState& lobby, InputId input, MenuAction action);

}
