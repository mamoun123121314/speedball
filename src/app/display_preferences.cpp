#include "app/display_preferences.hpp"
#include "platform/window.hpp"

#include <chrono>
#include <fstream>
#include <locale>
#include <string>

namespace speedball {
namespace {
bool valid_width(int percent)
{
    return percent >= min_fullscreen_width_percent && percent <= max_fullscreen_width_percent;
}
}

int load_fullscreen_width(const std::filesystem::path& path)
{
    std::ifstream input(path);
    input.imbue(std::locale::classic());
    int percent;
    if (!(input >> percent) || !valid_width(percent)) return max_fullscreen_width_percent;
    input >> std::ws;
    return input.eof() && !input.bad() ? percent : max_fullscreen_width_percent;
}

bool save_fullscreen_width(const std::filesystem::path& path, int percent)
{
    if (path.filename().empty() || !valid_width(percent)) return false;

    // Reserve private staging space so simultaneous saves never share a partial file.
    auto staging = path;
    staging += ".tmp-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    std::error_code error;
    if (!std::filesystem::create_directory(staging, error)) return false;

    const auto temporary = staging / "width";
    std::ofstream output(temporary);
    output.imbue(std::locale::classic());
    output << percent << '\n';
    output.close();
    bool saved = false;
    if (output) {
        std::filesystem::rename(temporary, path, error);
        saved = !error;
    }
    if (!saved) std::filesystem::remove(temporary, error);
    std::filesystem::remove(staging, error);
    return saved;
}

}
