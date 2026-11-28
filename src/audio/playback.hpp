#pragma once

#include "audio/cues.hpp"

#include <filesystem>
#include <memory>
#include <span>

namespace speedball {

void check_audio_assets(const std::filesystem::path& root);

class Playback {
public:
    explicit Playback(const std::filesystem::path& root);
    ~Playback();
    void update(Music music, std::span<const Sound> sounds);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
