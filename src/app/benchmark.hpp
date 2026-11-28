#pragma once

#include "platform/window.hpp"
#include <filesystem>

namespace speedball {
int run_benchmark(const std::filesystem::path& assets, Size window, bool timed);
}
