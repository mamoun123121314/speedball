#include "view/setup_view.hpp"

#include <gtest/gtest.h>

namespace speedball {
namespace {
TEST(SetupView, FourDuplicatePicksFitWithoutCoveringCardContent)
{
    LobbyState lobby{false, Mode::TwoVsTwo};
    for (int i = 0; i < 4; ++i) {
        auto& seat = lobby.seats[i];
        seat.input = InputId{InputKind::Controller, i};
        seat.team = i < 2 ? Side::Left : Side::Right;
        seat.locked = true;
    }
    const auto frame = make_setup_frame(lobby);
    EXPECT_TRUE(frame.ready);
    EXPECT_EQ(frame.cards[0].name, "Layne");
    EXPECT_EQ(frame.cards[1].description, "Spiked hair. All attitude.");
    EXPECT_EQ(frame.cards[2].name, "Kurt");
    EXPECT_EQ(frame.cards[3].name, "Chris");
    const auto& card = frame.cards[0];
    ASSERT_EQ(card.badge_count, 4);
    EXPECT_EQ(card.badges[0].label, "P1 · PURPLE");
    EXPECT_EQ(card.badges[3].label, "P4 · GREEN");
    for (const auto& badge : card.badges) {
        EXPECT_GE(badge.bounds.x, card.bounds.x);
        EXPECT_LE(badge.bounds.x + badge.bounds.width, card.bounds.x + card.bounds.width);
        EXPECT_GE(badge.bounds.y, card.portrait.y + card.portrait.height);
        EXPECT_GE(badge.bounds.y, card.description_bounds.y + card.description_bounds.height);
        EXPECT_LE(badge.bounds.y + badge.bounds.height, card.bounds.y + card.bounds.height);
    }
    EXPECT_LE(card.badges[0].bounds.x + card.badges[0].bounds.width, card.badges[1].bounds.x);
    EXPECT_LE(card.badges[0].bounds.y + card.badges[0].bounds.height, card.badges[2].bounds.y);
    lobby.seats[0].locked = false;
    const auto browsing = make_setup_frame(lobby);
    EXPECT_FALSE(browsing.ready);
    EXPECT_FALSE(browsing.cards[0].badges[0].locked);
}
}
}
