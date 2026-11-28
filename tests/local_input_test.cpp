#include "platform/input.hpp"

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <gtest/gtest.h>
#include <vector>

namespace speedball {
namespace {
TEST(LocalInput, KeyboardLayoutsAreDistinctAndRepeatsAreIgnored)
{
    LocalInput input;
    std::vector<LocalInputEvent> events;
    const InputSink record = [&](LocalInputEvent event) { events.push_back(event); };
    SDL_Event event{};
    event.type = SDL_KEYDOWN;
    event.key.keysym.sym = SDLK_SPACE;
    input.dispatch(event, record);
    event.key.repeat = 1;
    input.dispatch(event, record);
    event.key.repeat = 0;
    event.key.keysym.sym = SDLK_RETURN;
    input.dispatch(event, record);
    event.type = SDL_KEYUP;
    input.dispatch(event, record);
    ASSERT_EQ(events.size(), 3u);
    EXPECT_EQ(events[0].input, (InputId{InputKind::Keyboard, 0}));
    EXPECT_EQ(events[1].input, (InputId{InputKind::Keyboard, 1}));
    EXPECT_EQ(events[1].button, LocalButton::Confirm);
    EXPECT_FALSE(events[2].pressed);
}
TEST(LocalInput, PowerBindingsForwardBothEdgesWithoutRepeat)
{
    LocalInput input;
    std::vector<LocalInputEvent> events;
    const InputSink record = [&](LocalInputEvent event) { events.push_back(event); };
    for (const SDL_Keycode key : {SDLK_f, SDLK_SLASH, SDLK_KP_0}) {
        SDL_Event event{};
        event.type = SDL_KEYDOWN;
        event.key.keysym.sym = key;
        input.dispatch(event, record);
        event.key.repeat = 1;
        input.dispatch(event, record);
        event.key.repeat = 0;
        event.type = SDL_KEYUP;
        input.dispatch(event, record);
    }
    ASSERT_EQ(events.size(), 6u);
    for (std::size_t i = 0; i < events.size(); ++i) {
        EXPECT_EQ(events[i].button, LocalButton::Power);
        EXPECT_EQ(events[i].pressed, i % 2 == 0);
        EXPECT_EQ(events[i].input, (InputId{InputKind::Keyboard, i < 2 ? 0 : 1}));
    }
}

TEST(LocalInput, VirtualControllerDispatchUsesInstanceId)
{
    SDL_SetMainReady();
    ASSERT_EQ(SDL_Init(SDL_INIT_GAMECONTROLLER), 0) << SDL_GetError();
    struct Session { ~Session() { SDL_Quit(); } } session;
    const int index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
        SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0);
    ASSERT_GE(index, 0) << SDL_GetError();
    struct VirtualPad {
        int index;
        ~VirtualPad() { SDL_JoystickDetachVirtual(index); }
    } pad{index};
    const auto instance = SDL_JoystickGetDeviceInstanceID(index);
    ASSERT_GE(instance, 0);

    LocalInput input;
    std::vector<LocalInputEvent> events;
    const InputSink record = [&](LocalInputEvent event) { events.push_back(event); };
    SDL_Event event{};
    event.type = SDL_CONTROLLERDEVICEADDED;
    event.cdevice.which = index;
    input.dispatch(event, record);
    event = {};
    event.type = SDL_CONTROLLERBUTTONDOWN;
    event.cbutton.which = instance;
    event.cbutton.button = SDL_CONTROLLER_BUTTON_A;
    input.dispatch(event, record);
    event.cbutton.button = SDL_CONTROLLER_BUTTON_X;
    input.dispatch(event, record);
    event.type = SDL_CONTROLLERBUTTONUP;
    input.dispatch(event, record);
    event = {};
    event.type = SDL_CONTROLLERDEVICEREMOVED;
    event.cdevice.which = instance;
    input.dispatch(event, record);
    ASSERT_EQ(events.size(), 5u);
    EXPECT_EQ(events[0].button, LocalButton::ControllerConnected);
    EXPECT_EQ(events[0].input, (InputId{InputKind::Controller, instance}));
    EXPECT_EQ(events[1].button, LocalButton::Confirm);
    EXPECT_EQ(events[1].pad_button, PadButton::South);
    EXPECT_EQ(events[2].input, events[0].input);
    EXPECT_EQ(events[2].button, LocalButton::Power);
    EXPECT_TRUE(events[2].pressed);
    EXPECT_EQ(events[3].button, LocalButton::Power);
    EXPECT_EQ(events[3].pad_button, PadButton::West);
    EXPECT_FALSE(events[3].pressed);
    EXPECT_EQ(events[4].button, LocalButton::Disconnected);
}

}
}
