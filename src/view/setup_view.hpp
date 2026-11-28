#pragma once

#include "app/lobby.hpp"
#include "platform/window.hpp"

#include <string>
#include <vector>

namespace speedball {

inline constexpr int setup_render_scale = 2;
inline constexpr int bio_character_width = 3;
inline constexpr float bio_line_pitch = 5.5f;

struct SetupBadge { Rect bounds; std::string label; Side team{}; bool locked{}; };
struct SetupCard {
    Rect bounds, portrait, description_bounds;
    std::string_view name, description;
    std::vector<std::string_view> description_lines;
    std::array<SetupBadge, 4> badges;
    int badge_count{};
};
struct MapMarker { int player; arena::MapId map; Side team; bool locked; };
struct SetupFrame {
    bool voting{};
    std::optional<arena::MapId> winner;
    std::vector<MapMarker> votes;
    bool title{}, ready{};
    Mode mode{};
    std::array<SetupCard, 4> cards;
    std::array<std::string, 4> seat_status;
};
SetupFrame make_setup_frame(const LobbyState& lobby);

}
