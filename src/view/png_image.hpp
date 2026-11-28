#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

namespace speedball {

struct PngImage { int width{}, height{}; std::vector<std::uint8_t> rgba; };
PngImage read_png(const std::filesystem::path& path, int width, int height);

}
