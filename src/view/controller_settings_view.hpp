#pragma once

#include "view/pixel_text.hpp"

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace speedball {

struct ControllerDeviceView {
    int id;
    std::string name;
    int player{};
    std::string_view activity;
};

struct ControllerSettingsFrame {
    std::vector<ControllerDeviceView> devices;
    std::optional<int> active_device;
    int player{1};
    int row{};
    bool capturing{};
    std::array<std::string_view, 2> binding_labels;
    std::string_view slot_status, hint;
};

class ControllerSettingsView {
public:
    explicit ControllerSettingsView(SDL_Renderer& renderer);
    void draw(const ControllerSettingsFrame& frame) const;

private:
    SDL_Renderer& renderer_;
    PixelFont font_;
};

}
