#include "platform/input.hpp"

#define SDL_MAIN_HANDLED
#include <SDL.h>

#include <array>
#include <map>
#include <optional>
#include <utility>

namespace speedball {
namespace {
using Button = LocalButton;

std::optional<LocalInputEvent> keyboard_button(SDL_Keycode key, bool pressed)
{
    switch (key) {
    case SDLK_a: return LocalInputEvent{{InputKind::Keyboard, 0}, Button::Left, pressed};
    case SDLK_d: return LocalInputEvent{{InputKind::Keyboard, 0}, Button::Right, pressed};
    case SDLK_w: return LocalInputEvent{{InputKind::Keyboard, 0}, Button::Up, pressed};
    case SDLK_s: return LocalInputEvent{{InputKind::Keyboard, 0}, Button::Down, pressed};
    case SDLK_SPACE: return LocalInputEvent{{InputKind::Keyboard, 0}, Button::Confirm, pressed};
    case SDLK_q: return LocalInputEvent{{InputKind::Keyboard, 0}, Button::Back, pressed};
    case SDLK_e: return LocalInputEvent{{InputKind::Keyboard, 0}, Button::Start, pressed};
    case SDLK_f: return LocalInputEvent{{InputKind::Keyboard, 0}, Button::Power, pressed};
    case SDLK_LEFT: return LocalInputEvent{{InputKind::Keyboard, 1}, Button::Left, pressed};
    case SDLK_RIGHT: return LocalInputEvent{{InputKind::Keyboard, 1}, Button::Right, pressed};
    case SDLK_UP: return LocalInputEvent{{InputKind::Keyboard, 1}, Button::Up, pressed};
    case SDLK_DOWN: return LocalInputEvent{{InputKind::Keyboard, 1}, Button::Down, pressed};
    case SDLK_RETURN: return LocalInputEvent{{InputKind::Keyboard, 1}, Button::Confirm, pressed};
    case SDLK_BACKSPACE: return LocalInputEvent{{InputKind::Keyboard, 1}, Button::Back, pressed};
    case SDLK_SLASH: case SDLK_KP_0: return LocalInputEvent{{InputKind::Keyboard, 1}, Button::Power, pressed};
    case SDLK_RSHIFT: return LocalInputEvent{{InputKind::Keyboard, 1}, Button::Start, pressed};
    case SDLK_ESCAPE: return LocalInputEvent{{InputKind::Keyboard, -1}, Button::Pause, pressed};
    default: return {};
    }
}
}

struct LocalInput::Impl {
    using Handle = std::unique_ptr<SDL_GameController, decltype(&SDL_GameControllerClose)>;
    struct Controller {
        Handle handle;
        std::array<bool, 4> dpad{};
        std::array<bool, 4> stick{};
    };
    std::map<SDL_JoystickID, Controller> controllers;
};

LocalInput::LocalInput() : impl_(std::make_unique<Impl>()) {}
LocalInput::~LocalInput() = default;

void LocalInput::dispatch(const SDL_Event& event, const InputSink& sink)
{
    if (!sink) return;
    if (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP) {
        if (!event.key.repeat)
            if (const auto input = keyboard_button(event.key.keysym.sym, event.type == SDL_KEYDOWN)) sink(*input);
        return;
    }
    if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
        for (auto& [id, pad] : impl_->controllers) { pad.dpad = {}; pad.stick = {}; }
        return;
    }
    if (event.type == SDL_CONTROLLERDEVICEADDED) {
        Impl::Handle handle(SDL_GameControllerOpen(event.cdevice.which), SDL_GameControllerClose);
        if (handle) {
            const SDL_JoystickID id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(handle.get()));
            if (id >= 0) impl_->controllers.try_emplace(id, Impl::Controller{std::move(handle)});
        }
        return;
    }
    if (event.type == SDL_CONTROLLERDEVICEREMOVED) {
        if (impl_->controllers.erase(event.cdevice.which))
            sink({{InputKind::Controller, event.cdevice.which}, Button::Disconnected});
        return;
    }
    const bool axis = event.type == SDL_CONTROLLERAXISMOTION;
    if (!axis && event.type != SDL_CONTROLLERBUTTONDOWN && event.type != SDL_CONTROLLERBUTTONUP) return;
    const int id = axis ? event.caxis.which : event.cbutton.which;
    const auto it = impl_->controllers.find(id);
    if (it == impl_->controllers.end()) return;
    const InputId source{InputKind::Controller, id};
    auto& pad = it->second;
    constexpr std::array directions{Button::Left, Button::Right, Button::Up, Button::Down};
    const auto directional = [&](int i, bool& source_state, bool pressed) {
        const bool before = pad.dpad[i] || pad.stick[i];
        source_state = pressed;
        const bool after = pad.dpad[i] || pad.stick[i];
        if (before != after) sink({source, directions[i], after});
    };
    if (axis) {
        const int value = event.caxis.value;
        const auto stick = [&](int i, int magnitude) {
            directional(i, pad.stick[i], magnitude > (pad.stick[i] ? 10000 : 15000));
        };
        if (event.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX) { stick(0, -value); stick(1, value); }
        if (event.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) { stick(2, -value); stick(3, value); }
        return;
    }
    const bool pressed = event.type == SDL_CONTROLLERBUTTONDOWN;
    switch (event.cbutton.button) {
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: directional(0, pad.dpad[0], pressed); break;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: directional(1, pad.dpad[1], pressed); break;
    case SDL_CONTROLLER_BUTTON_DPAD_UP: directional(2, pad.dpad[2], pressed); break;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: directional(3, pad.dpad[3], pressed); break;
    case SDL_CONTROLLER_BUTTON_A: sink({source, Button::Confirm, pressed}); break;
    case SDL_CONTROLLER_BUTTON_X: sink({source, Button::Power, pressed}); break;
    case SDL_CONTROLLER_BUTTON_B: sink({source, Button::Back, pressed}); break;
    case SDL_CONTROLLER_BUTTON_START: sink({source, Button::Start, pressed}); break;
    default: break;
    }
}

}
