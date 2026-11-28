#include "view/controller_settings_view.hpp"

#define SDL_MAIN_HANDLED
#include <SDL.h>

#include <algorithm>

namespace speedball {

ControllerSettingsView::ControllerSettingsView(SDL_Renderer& renderer) : renderer_(renderer), font_(renderer) {}

void ControllerSettingsView::draw(const ControllerSettingsFrame& frame) const
{
    constexpr SDL_Color white{236, 234, 241, 255}, dim{167, 163, 184, 255}, violet{212, 144, 255, 255};
    constexpr SDL_Color green{80, 255, 124, 255}, panel{25, 23, 31, 255}, selected{55, 37, 71, 255};
    const auto fill = [&](SDL_Rect box, SDL_Color color) {
        SDL_SetRenderDrawColor(&renderer_, color.r, color.g, color.b, color.a);
        SDL_RenderFillRect(&renderer_, &box);
    };
    const auto text = [&](int x, int y, std::string_view label, SDL_Color color) {
        font_.draw(x, y, label, color);
    };
    font_.draw(8, 6, "CONTROLLER SETTINGS", violet, 2, 2);
    text(8, 23, "DETECTED CONTROLLERS: " + std::to_string(frame.devices.size()), white);
    if (frame.devices.empty()) text(12, 42, "NO CONTROLLER DETECTED - CONNECT VIA USB OR BLUETOOTH", dim);

    constexpr std::size_t visible_rows = 5;
    const auto active = std::ranges::find_if(frame.devices,
        [&](const ControllerDeviceView& pad) { return frame.active_device == pad.id; });
    const std::size_t active_index = active == frame.devices.end() ? 0 : active - frame.devices.begin();
    const std::size_t first = active_index < visible_rows ? 0 : active_index - visible_rows + 1;
    for (std::size_t i = first; i < std::min(frame.devices.size(), first + visible_rows); ++i) {
        const auto& pad = frame.devices[i];
        const int y = 34 + 10 * static_cast<int>(i - first);
        fill({8, y-2, 304, 9}, panel);
        text(12, y, "#" + std::to_string(pad.id), dim);
        text(59, y, std::string_view(pad.name).substr(0, 31), white);
        text(187, y, pad.player ? "P" + std::to_string(pad.player) : "NOT JOINED", dim);
        text(234, y, pad.activity.empty() ? "CONNECTED" : pad.activity, pad.activity.empty() ? dim : green);
    }
    text(8, 86, "PRESS A BUTTON TO IDENTIFY A CONTROLLER", dim);
    for (int i = 1; i <= 4; ++i) {
        const int x = 8 + (i-1)*26;
        fill({x, 99, 22, 12}, i == frame.player ? selected : panel);
        text(x+6, 102, "P" + std::to_string(i), i == frame.player ? violet : dim);
    }
    text(117, 102, frame.slot_status, white);
    constexpr std::array<std::string_view, 3> actions{"JUMP", "HEATING UP", "RESET TO DEFAULTS"};
    for (int row = 0; row < 3; ++row) {
        const int y = 117 + row*12;
        fill({8, y-2, 304, 11}, row == frame.row ? selected : panel);
        text(12, y, actions[row], row == frame.row ? violet : white);
        if (row < 2) text(178, y, frame.binding_labels[row], white);
    }
    text(8, 155, frame.hint, frame.capturing ? green : white);
    text(8, 168, frame.capturing ? "ESC / START: CANCEL" : "BACK / ESC / START: CLOSE", dim);
}

}
