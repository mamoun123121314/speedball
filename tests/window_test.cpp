#include "platform/window.hpp"

#include <gtest/gtest.h>

namespace speedball {

TEST(Viewport, CentersWideArenaInFourByThreeOutput)
{
    EXPECT_EQ(fit_viewport({640, 480}, {320, 180}), (Rect{0, 60, 640, 360}));
}

TEST(Viewport, UsesFullMatchingOutput)
{
    EXPECT_EQ(fit_viewport({640, 360}, {320, 180}), (Rect{0, 0, 640, 360}));
}

TEST(Viewport, SkipsInvalidDimensions)
{
    EXPECT_EQ(fit_viewport({0, 0}, {320, 180}), Rect{});
    EXPECT_EQ(fit_viewport({640, 480}, {320, -1}), Rect{});
}

}
