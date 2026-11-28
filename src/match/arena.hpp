#pragma once

#include <array>

namespace speedball::arena {

struct Box { float left, right, bottom, top; };
inline constexpr int width = 320, height = 180;
inline constexpr Box field{7, 312, 12, 170};
inline constexpr float portal_left = 147, portal_right = 173;
inline constexpr float goal_bottom = 48, goal_top = 94;
inline constexpr std::array<Box, 3> platforms{{{139,181,116,119}, {62,110,67,70}, {210,258,67,70}}};
inline constexpr std::array<Box, 2> smog{{{7,45,33,112}, {274,312,33,112}}};

}
