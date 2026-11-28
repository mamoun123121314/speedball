#include "match/arena.hpp"
#include "view/arena_view.hpp"

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <gtest/gtest.h>

namespace speedball {
namespace {
TEST(PowerView, ReadyBadgeAndAimStayInView)
{
    const std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)> surface(
        SDL_CreateRGBSurfaceWithFormat(0, arena::width, arena::height, 32, SDL_PIXELFORMAT_RGBA32), SDL_FreeSurface);
    ASSERT_TRUE(surface) << SDL_GetError();
    const std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateSoftwareRenderer(surface.get()), SDL_DestroyRenderer);
    ASSERT_TRUE(renderer) << SDL_GetError();
    ArenaView view(*renderer, SPEEDBALL_TEST_ASSETS);
    const auto color_at = [&](int x, int y) {
        const SDL_Rect cell{x,y,1,1};
        std::array<std::uint8_t,4> rgba{};
        EXPECT_EQ(SDL_RenderReadPixels(renderer.get(), &cell, SDL_PIXELFORMAT_RGBA32, rgba.data(), 4), 0);
        return rgba;
    };
    ArenaFrame frame{};
    frame.seat_count = 1;
    frame.seats[0] = {19, 33, 0, true, false, true, 0, 1};
    frame.ball_x = 11;
    frame.ball_y = 13;
    view.draw_frame(frame);
    const auto locked = color_at(28,30);
    EXPECT_EQ(locked[0], locked[1]);
    EXPECT_EQ(locked[1], locked[2]);
    frame.heat_ready[0] = true;
    frame.power_aim = PowerAimView{0, 0, -1, 10};
    view.draw_frame(frame);
    EXPECT_NE(color_at(28,30), locked);
    const std::array<std::uint8_t,4> arrow_color{255,218,101,255};
    EXPECT_EQ(color_at(11,6), arrow_color);
    EXPECT_NE(color_at(5,6), arrow_color);
}
}
}
