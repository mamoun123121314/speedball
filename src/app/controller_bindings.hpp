#pragma once

#include "platform/input.hpp"

#include <array>
#include <string_view>

namespace speedball {

enum class ControllerAction { Jump, Power };
struct ControllerBinding {
    PadButton jump{PadButton::South};
    PadButton power{PadButton::West};
};
using ControllerBindings = std::array<ControllerBinding, 4>;

bool bind_button(ControllerBinding& binding, ControllerAction action, PadButton button);
std::string_view pad_button_label(PadButton button);
ControllerBindings load_controller_bindings(const std::filesystem::path& path);
bool save_controller_bindings(const std::filesystem::path& path, const ControllerBindings& bindings);

}
