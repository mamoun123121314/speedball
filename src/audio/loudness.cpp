#include "audio/loudness.hpp"

#include <SDL_mixer.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>

namespace speedball {

TrackLevels load_track_loudness(const std::filesystem::path& path)
{
    TrackLevels levels;
    std::ifstream input(path);
    if (!input) return levels;
    const auto document = nlohmann::json::parse(input, nullptr, false);
    if (!document.is_object()) return levels;
    for (const auto& [filename, entry] : document.items()) {
        const auto loudness = entry.find("lufs");
        const auto peak = entry.find("true_peak_db");
        if (loudness == entry.end() || peak == entry.end() || !loudness->is_number() || !peak->is_number()) continue;
        const TrackLoudness value{loudness->get<double>(), peak->get<double>()};
        if (std::isfinite(value.lufs) && std::isfinite(value.true_peak_db))
            levels.emplace(std::u8string(filename.begin(), filename.end()), value);
    }
    return levels;
}

int normalized_music_volume(TrackLoudness levels)
{
    // Let very quiet or high-peak tracks fall short rather than boosting or limiting them.
    constexpr double target_lufs = -24;
    constexpr double peak_ceiling_db = -4;
    const double target_gain = std::min(0.0, target_lufs - levels.lufs);
    const double peak_gain = std::min(0.0, peak_ceiling_db - levels.true_peak_db);
    const auto target = std::lround(MIX_MAX_VOLUME * std::pow(10.0, target_gain / 20));
    const auto ceiling = static_cast<long>(MIX_MAX_VOLUME * std::pow(10.0, peak_gain / 20));
    return static_cast<int>(std::min(target, ceiling));
}

}
