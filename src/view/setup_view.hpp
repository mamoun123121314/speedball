#pragma once

#include "app/lobby.hpp"
#include "platform/window.hpp"

#include <string>

namespace speedball {

struct SetupBadge { Rect bounds; std::string label; Side team{}; bool locked{}; };
struct SetupCard {
    Rect bounds, portrait, description_bounds;
    std::string_view name, description;
    std::array<SetupBadge, 4> badges;
    int badge_count{};
};
struct SetupFrame {
    bool title{}, ready{};
    Mode mode{};
    std::array<SetupCard, 4> cards;
    std::array<std::string, 4> seat_status;
};
SetupFrame make_setup_frame(const LobbyState& lobby);

}
