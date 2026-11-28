#include "app/lobby.hpp"

#include <gtest/gtest.h>

namespace speedball {
namespace {
constexpr InputId keys{InputKind::Keyboard, 0}, arrows{InputKind::Keyboard, 1};
constexpr InputId pad(int id) { return {InputKind::Controller, id}; }

TEST(Lobby, TitleModeCyclesInEitherDirection)
{
    LobbyState lobby;
    for (const MenuAction direction : {MenuAction::Left, MenuAction::Right}) {
        handle_menu(lobby, keys, direction);
        EXPECT_EQ(lobby.mode, Mode::TwoVsTwo);
        handle_menu(lobby, keys, direction);
        EXPECT_EQ(lobby.mode, Mode::OneVsOne);
    }
}

TEST(Lobby, RequiresExplicitBalancedAndLockedLineup)
{
    LobbyState lobby;
    EXPECT_FALSE(handle_menu(lobby, keys, MenuAction::Confirm));
    EXPECT_FALSE(lobby.title);
    EXPECT_FALSE(lobby.seats[0].input);
    handle_menu(lobby, keys, MenuAction::Confirm);
    EXPECT_FALSE(lobby.seats[0].team);
    handle_menu(lobby, keys, MenuAction::Confirm);
    handle_menu(lobby, keys, MenuAction::Confirm);
    handle_menu(lobby, arrows, MenuAction::Confirm);
    handle_menu(lobby, arrows, MenuAction::Confirm);
    EXPECT_EQ(lobby.seats[1].status, "TEAM FULL");
    EXPECT_FALSE(lobby.seats[1].team);
    handle_menu(lobby, arrows, MenuAction::Right);
    handle_menu(lobby, arrows, MenuAction::Confirm);
    EXPECT_FALSE(ready(lobby));
    EXPECT_FALSE(handle_menu(lobby, arrows, MenuAction::Confirm));
    EXPECT_TRUE(ready(lobby));
    EXPECT_FALSE(handle_menu(lobby, pad(1), MenuAction::Start));
    const auto lineup = handle_menu(lobby, arrows, MenuAction::Start);
    ASSERT_TRUE(lineup);
    EXPECT_EQ(lineup->seats[0].character, lineup->seats[1].character);
    EXPECT_EQ(lineup->seats[1].team, Side::Right);
}

TEST(Lobby, SupportsMixedTwoVersusTwoAndKeepsSeatNumbers)
{
    for (int keyboards : {0,1,2}) {
        LobbyState lobby;
        handle_menu(lobby, keys, MenuAction::Right);
        handle_menu(lobby, keys, MenuAction::Confirm);
        std::array<InputId, 4> inputs{pad(0), pad(1), pad(2), pad(3)};
        if (keyboards > 0) inputs[0] = keys;
        if (keyboards > 1) inputs[1] = arrows;
        for (int i = 0; i < 4; ++i) {
            const auto input = inputs[i];
            handle_menu(lobby, input, MenuAction::Confirm);
            if (i % 2 == 0) handle_menu(lobby, input, MenuAction::Right);
            handle_menu(lobby, input, MenuAction::Confirm);
            handle_menu(lobby, input, MenuAction::Confirm);
        }
        ASSERT_TRUE(ready(lobby));
        const auto lineup = handle_menu(lobby, inputs[0], MenuAction::Start);
        ASSERT_TRUE(lineup);
        EXPECT_EQ(lineup->seats[0].player, 2);
        EXPECT_EQ(lineup->seats[2].player, 1);
        handle_menu(lobby, inputs[0], MenuAction::Disconnected);
        EXPECT_FALSE(ready(lobby));
        EXPECT_FALSE(lobby.seats[0].input);
        EXPECT_EQ(lobby.seats[1].input, inputs[1]);
        EXPECT_TRUE(lobby.seats[1].locked);
    }
}

TEST(Lobby, BackUnwindsOneStepAndEmptyLobbyReturnsToTitle)
{
    LobbyState lobby;
    for (int i = 0; i < 4; ++i) handle_menu(lobby, keys, MenuAction::Confirm);
    ASSERT_TRUE(lobby.seats[0].locked);
    handle_menu(lobby, keys, MenuAction::Back);
    EXPECT_FALSE(lobby.seats[0].locked);
    EXPECT_TRUE(lobby.seats[0].team);
    handle_menu(lobby, keys, MenuAction::Back);
    EXPECT_FALSE(lobby.seats[0].team);
    handle_menu(lobby, keys, MenuAction::Back);
    EXPECT_FALSE(lobby.seats[0].input);
    handle_menu(lobby, keys, MenuAction::Back);
    EXPECT_TRUE(lobby.title);
}
}
}
