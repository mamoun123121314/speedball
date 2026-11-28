#pragma once

#include <filesystem>

namespace speedball {

int load_fullscreen_width(const std::filesystem::path& path);
bool save_fullscreen_width(const std::filesystem::path& path, int percent);

}
