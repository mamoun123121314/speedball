#include "app/game_layer.hpp"

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <gtest/gtest.h>

#include <array>
#include <optional>
#include <vector>

namespace speedball {
namespace {
class VirtualController : public ::testing::Test {
protected:
    struct Pad {
        int index{-1};
        SDL_Joystick* joystick{};
        SDL_JoystickID id{-1};
    };
    std::array<Pad, 4> pads;
    std::optional<LocalInput> input;
    std::vector<LocalInputEvent> events;
    InputSink sink = [this](LocalInputEvent e) { events.push_back(e); };

    void SetUp() override
    {
        SDL_SetMainReady();
        ASSERT_EQ(SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER), 0) << SDL_GetError();
        input.emplace();
        for (auto& pad : pads) {
            pad.index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
                SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0);
            ASSERT_GE(pad.index, 0) << SDL_GetError();
            pad.joystick = SDL_JoystickOpen(pad.index);
            ASSERT_NE(pad.joystick, nullptr) << SDL_GetError();
            pad.id = SDL_JoystickInstanceID(pad.joystick);
            ASSERT_GE(pad.id, 0) << SDL_GetError();
        }
        pump(); // Discover all four through SDL's real device-added events.
    }

    void TearDown() override
    {
        input.reset();
        // Detaching a joystick renumbers the device indices above it.
        for (auto p = pads.rbegin(); p != pads.rend(); ++p) {
            if (p->joystick) SDL_JoystickClose(p->joystick);
            if (p->index >= 0) EXPECT_EQ(SDL_JoystickDetachVirtual(p->index), 0) << SDL_GetError();
        }
        SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
    }

    void pump()
    {
        SDL_JoystickUpdate();
        SDL_Event event;
        while (SDL_PollEvent(&event)) input->dispatch(event, sink);
    }

    void button(int pad, SDL_GameControllerButton button, bool down)
    {
        ASSERT_EQ(SDL_JoystickSetVirtualButton(pads[pad].joystick, button, down), 0) << SDL_GetError();
        pump();
    }

    void axis(int pad, SDL_GameControllerAxis axis, Sint16 value)
    {
        ASSERT_EQ(SDL_JoystickSetVirtualAxis(pads[pad].joystick, axis, value), 0) << SDL_GetError();
        pump();
    }

    void tap(int pad, SDL_GameControllerButton b)
    {
        button(pad, b, true);
        button(pad, b, false);
    }

    void expect_edge(int pad, LocalButton button, bool pressed)
    {
        ASSERT_EQ(events.size(), 1u);
        EXPECT_EQ(events[0].input, (InputId{InputKind::Controller, pads[pad].id}));
        EXPECT_EQ(events[0].button, button);
        EXPECT_EQ(events[0].pressed, pressed);
        events.clear();
    }
};

TEST_F(VirtualController, MappingAndIsolation)
{
    struct Binding { SDL_GameControllerButton raw; LocalButton action; };
    constexpr Binding buttons[]{
        {SDL_CONTROLLER_BUTTON_A, LocalButton::Confirm}, {SDL_CONTROLLER_BUTTON_B, LocalButton::Back},
        {SDL_CONTROLLER_BUTTON_START, LocalButton::Start},
        {SDL_CONTROLLER_BUTTON_DPAD_LEFT, LocalButton::Left}, {SDL_CONTROLLER_BUTTON_DPAD_RIGHT, LocalButton::Right},
        {SDL_CONTROLLER_BUTTON_DPAD_UP, LocalButton::Up}, {SDL_CONTROLLER_BUTTON_DPAD_DOWN, LocalButton::Down},
    };
    struct Direction { SDL_GameControllerAxis axis; Sint16 value; LocalButton action; };
    constexpr Direction directions[]{
        {SDL_CONTROLLER_AXIS_LEFTX, -24000, LocalButton::Left}, {SDL_CONTROLLER_AXIS_LEFTX, 24000, LocalButton::Right},
        {SDL_CONTROLLER_AXIS_LEFTY, -24000, LocalButton::Up}, {SDL_CONTROLLER_AXIS_LEFTY, 24000, LocalButton::Down},
    };
    for (int p = 0; p < 4; ++p) {
        SCOPED_TRACE(p);
        for (auto [raw, action] : buttons) {
            SCOPED_TRACE(SDL_GameControllerGetStringForButton(raw));
            for (bool down : {true, false}) {
                button(p, raw, down);
                ASSERT_NO_FATAL_FAILURE(expect_edge(p, action, down));
            }
        }
        for (auto [raw, value, action] : directions) {
            SCOPED_TRACE(SDL_GameControllerGetStringForAxis(raw));
            axis(p, raw, value);
            ASSERT_NO_FATAL_FAILURE(expect_edge(p, action, true));
            axis(p, raw, 0);
            ASSERT_NO_FATAL_FAILURE(expect_edge(p, action, false));
        }
    }
    for (bool down : {true, false}) {
        for (int p : {0, 3}) {
            button(p, SDL_CONTROLLER_BUTTON_DPAD_LEFT, down);
            ASSERT_NO_FATAL_FAILURE(expect_edge(p, LocalButton::Left, down));
        }
    }
}

TEST_F(VirtualController, FourPadsStartTwoVsTwo)
{
    GameLayer game;
    sink = [&](LocalInputEvent e) { game.on_input(e); };
    constexpr int host = 3;
    ASSERT_TRUE(game.setup_frame()->title);
    tap(host, SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
    tap(host, SDL_CONTROLLER_BUTTON_START);
    auto setup = game.setup_frame();
    ASSERT_TRUE(setup);
    ASSERT_FALSE(setup->title);
    ASSERT_EQ(setup->mode, Mode::TwoVsTwo);
    EXPECT_EQ(setup->seat_status[0], "P1 PRESS CONFIRM TO JOIN");

    // Join order differs from device order; kickoff also groups seats by team.
    constexpr std::array pad_for_player{2, 0, 3, 1};
    for (int p = 0; p < 4; ++p) {
        const int pad = pad_for_player[p];
        tap(pad, SDL_CONTROLLER_BUTTON_A);
        tap(pad, p % 2 == 0 ? SDL_CONTROLLER_BUTTON_DPAD_RIGHT : SDL_CONTROLLER_BUTTON_DPAD_LEFT);
        tap(pad, SDL_CONTROLLER_BUTTON_A);
        if (p == 1 || p == 3) tap(pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        if (p == 2 || p == 3) tap(pad, SDL_CONTROLLER_BUTTON_DPAD_DOWN);
        if (p == 3) {
            tap(host, SDL_CONTROLLER_BUTTON_START);
            setup = game.setup_frame();
            ASSERT_TRUE(setup);
            EXPECT_FALSE(setup->ready);
        }
        tap(pad, SDL_CONTROLLER_BUTTON_A);
    }
    setup = game.setup_frame();
    ASSERT_TRUE(setup);
    ASSERT_TRUE(setup->ready);
    tap(host, SDL_CONTROLLER_BUTTON_START);
    for (int pad : pad_for_player) tap(pad, SDL_CONTROLLER_BUTTON_A);
    game.OnUpdate(1.f);
    ASSERT_FALSE(game.setup_frame());

    const auto lineup = game.frame();
    ASSERT_EQ(lineup.seat_count, 4);
    constexpr std::array players{2, 4, 1, 3};
    constexpr std::array characters{Character::Scott, Character::Chris, Character::Layne, Character::Kurt};
    for (int seat = 0; seat < 4; ++seat) {
        SCOPED_TRACE(seat);
        EXPECT_EQ(lineup.seats[seat].player_number, players[seat]);
        EXPECT_EQ(lineup.seats[seat].character, static_cast<int>(characters[seat]));
        EXPECT_EQ(lineup.seats[seat].right_team, seat >= 2);

        const int pad = pad_for_player[players[seat] - 1];
        const auto before = game.frame();
        button(pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, true);
        game.OnUpdate(Hazel::Timestep(.04f));
        const auto after = game.frame();
        for (int other = 0; other < 4; ++other) {
            if (other == seat) EXPECT_GT(after.seats[other].x, before.seats[other].x);
            else EXPECT_FLOAT_EQ(after.seats[other].x, before.seats[other].x);
        }
        button(pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, false);
        game.OnUpdate(Hazel::Timestep(.06f)); // Let this player brake before testing the next pad.
    }
}
}
}
