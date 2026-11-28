#pragma once

#include <functional>
#include <memory>

union SDL_Event;

namespace speedball {

enum class InputKind { Keyboard, Controller };
struct InputId {
    InputKind kind{};
    int instance{};
    bool operator==(const InputId&) const = default;
};
enum class LocalButton { Left, Right, Up, Down, Confirm, Back, Start, Pause, Power, Disconnected };
struct LocalInputEvent { InputId input; LocalButton button; bool pressed{true}; };
using InputSink = std::function<void(LocalInputEvent)>;

class LocalInput {
public:
    LocalInput();
    ~LocalInput();
    void dispatch(const SDL_Event& event, const InputSink& sink);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
