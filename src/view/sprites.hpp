#pragma once

#include "platform/window.hpp"

#include <array>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace speedball {

struct SpriteSheet {
    int width{}, height{}, anchor_x{}, anchor_y{};
    std::array<Rect, 24> frames;
    std::vector<std::uint8_t> rgba;
};

std::array<SpriteSheet, 8> load_sheets(const std::filesystem::path& root);

}
