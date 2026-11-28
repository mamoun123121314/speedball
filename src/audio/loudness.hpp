#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>

namespace speedball {

struct TrackLoudness { double lufs, true_peak_db; };
using TrackLevels = std::unordered_map<std::u8string, TrackLoudness>;

TrackLevels load_track_loudness(const std::filesystem::path& path);
int normalized_music_volume(TrackLoudness levels);

}
