#pragma once

#include <array>
#include <string_view>
#include <vector>

namespace speedball::arena {

struct Box { float left, right, bottom, top; bool droppable{}; };
inline constexpr int width = 320, height = 180;
inline constexpr Box field{7, 312, 12, 170};
inline constexpr float portal_left = 147, portal_right = 173;
inline constexpr float goal_bottom = 48, goal_top = 94;
inline constexpr std::array<Box, 3> platforms{{{139,181,116,119,true}, {62,110,67,70,true}, {210,258,67,70,true}}};
inline constexpr std::array<Box, 2> smog{{{7,45,33,112}, {274,312,33,112}}};

enum class MapId { Default, Open, ThreePlatforms, FourPlatforms, FivePlatforms, Vertical };
inline constexpr int map_count = static_cast<int>(MapId::Vertical) + 1;
enum class Edge { Left, Right, Floor, Ceiling };
constexpr bool horizontal(Edge edge) { return edge == Edge::Floor || edge == Edge::Ceiling; }
constexpr float boundary(Edge edge) {
    switch (edge) {
    case Edge::Left: return field.left;
    case Edge::Right: return field.right;
    case Edge::Floor: return field.bottom;
    case Edge::Ceiling: return field.top;
    }
    return 0;
}
struct Mouth { Edge edge; float plane, low, high; bool green, defending_right; };
// Each lane joins opposite edges at the same offset.
struct Warp { bool floor_ceiling; float low, high; };
struct Corner { float cx, cy, radius; int sx, sy; };
struct Layout {
    std::string_view name;
    std::vector<Box> solids, clouds;
    std::vector<Mouth> goals;
    std::vector<Warp> warps;
    float kickoff_x, support_y, spawn_outer, spawn_inner;
    std::vector<Corner> corners;
};
const Layout& layout(MapId id);

}
