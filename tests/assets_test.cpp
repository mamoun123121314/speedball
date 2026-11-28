#include "view/sprites.hpp"

#include <gtest/gtest.h>

TEST(Assets, ActiveSheets)
{
    const auto sheets = speedball::load_sheets(SPEEDBALL_TEST_ASSETS);
    for (const auto& sheet : sheets) {
        EXPECT_EQ(sheet.frames.size(), 24);
        EXPECT_EQ(sheet.anchor_x, 64);
        EXPECT_EQ(sheet.anchor_y, 116);
        EXPECT_EQ(sheet.rgba.size(), 768u * 512u * 4u);
        for (const auto& frame : sheet.frames) {
            EXPECT_GE(frame.x, 0);
            EXPECT_GE(frame.y, 0);
            EXPECT_LE(frame.x + frame.width, sheet.width);
            EXPECT_LE(frame.y + frame.height, sheet.height);
        }
    }
}
