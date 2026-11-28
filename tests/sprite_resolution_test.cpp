#include "match/arena.hpp"
#include "view/arena_view.hpp"

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <gtest/gtest.h>

namespace speedball {
namespace {
TEST(SpriteResolution, GameplaySamplesExtraDetailWithoutChangingSpriteFootprint)
{
    EXPECT_EQ(arena_render_scale, 2);
    const std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)> surface(
        SDL_CreateRGBSurfaceWithFormat(0, arena::width * arena_render_scale, arena::height * arena_render_scale,
                                       32, SDL_PIXELFORMAT_RGBA32), SDL_FreeSurface);
    ASSERT_TRUE(surface) << SDL_GetError();
    const std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateSoftwareRenderer(surface.get()), SDL_DestroyRenderer);
    ASSERT_TRUE(renderer) << SDL_GetError();
    ASSERT_EQ(SDL_RenderSetScale(renderer.get(), arena_render_scale, arena_render_scale), 0);
    ArenaView view(*renderer, SPEEDBALL_TEST_ASSETS);
    ArenaFrame frame{};
    frame.seat_count = 1;
    frame.seats[0] = {130, 140};
    view.draw_frame(frame);

    constexpr int resolution = 32 * 2;
    const SDL_Rect sprite_bounds{(130 - 16) * 2, (140 - 29) * 2, resolution, resolution};
    std::vector<std::uint32_t> pixels(resolution * resolution);
    ASSERT_EQ(SDL_RenderReadPixels(renderer.get(), &sprite_bounds, SDL_PIXELFORMAT_RGBA32, pixels.data(), resolution * 4), 0);
    int subpixel_details = 0;
    for (int y = 0; y < resolution; y += 2)
        for (int x = 0; x < resolution; x += 2) {
            const int i = y * resolution + x;
            if (pixels[i] != pixels[i+1] || pixels[i] != pixels[i+resolution] || pixels[i] != pixels[i+resolution+1])
                ++subpixel_details;
        }
    EXPECT_GT(subpixel_details, 20);
}
}
}
