#include "match/arena.hpp"
#include "view/arena_view.hpp"

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <gtest/gtest.h>

namespace speedball {
namespace {
TEST(JumpCircles, InteriorFadesLinearlyAndOverlappingCirclesBlend)
{
    const std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)> surface(
        SDL_CreateRGBSurfaceWithFormat(0, arena::width, arena::height, 32, SDL_PIXELFORMAT_RGBA32), SDL_FreeSurface);
    ASSERT_TRUE(surface) << SDL_GetError();
    const std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateSoftwareRenderer(surface.get()), SDL_DestroyRenderer);
    ASSERT_TRUE(renderer) << SDL_GetError();
    ArenaView view(*renderer, SPEEDBALL_TEST_ASSETS);
    ArenaFrame frame{};
    frame.seat_count = 0;
    frame.jump_circles = {{120, 95, 0, true}};
    const auto green_at = [&](int x) {
        SDL_SetRenderDrawColor(renderer.get(), 0, 0, 0, 255);
        SDL_RenderClear(renderer.get());
        view.draw_frame(frame);
        const SDL_Rect sample{x,95,1,1};
        std::array<std::uint8_t, 4> rgba{};
        EXPECT_EQ(SDL_RenderReadPixels(renderer.get(), &sample, SDL_PIXELFORMAT_RGBA32, rgba.data(), 4), 0);
        return rgba[1];
    };
    const int full = green_at(120);
    EXPECT_GT(full, 50);
    EXPECT_LT(full, 160);
    EXPECT_GT(green_at(129), 0);
    EXPECT_EQ(green_at(131), 0);
    frame.jump_circles[0].age = .875f;
    EXPECT_NEAR(green_at(120), full / 2.f, 2);
    frame.jump_circles.push_back({123, 95, .875f, true});
    EXPECT_GT(green_at(120), full / 2.f);
    frame.jump_circles[0].age = frame.jump_circles[1].age = 1.75f;
    EXPECT_EQ(green_at(120), 0);
}

TEST(SpriteResolution, KurtKeepsThinGlassesHighlightsInBothFacings)
{
    const std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)> surface(
        SDL_CreateRGBSurfaceWithFormat(0, arena::width*2, arena::height*2, 32, SDL_PIXELFORMAT_RGBA32), SDL_FreeSurface);
    ASSERT_TRUE(surface);
    const std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateSoftwareRenderer(surface.get()), SDL_DestroyRenderer);
    ASSERT_TRUE(renderer);
    ASSERT_EQ(SDL_RenderSetScale(renderer.get(), 2, 2), 0);
    ArenaView view(*renderer, SPEEDBALL_TEST_ASSETS);
    ArenaFrame frame{};
    frame.seat_count = 1;
    frame.seats[0] = {130, 140, 0, false, false, false, 2};
    for (const bool left : {false, true}) {
        frame.seats[0].left = left;
        SDL_SetRenderDrawColor(renderer.get(), 0, 0, 0, 255);
        SDL_RenderClear(renderer.get());
        view.draw_frame(frame);
        // Each sample spans three white source pixels and one black pixel at the edge of a lens.
        const SDL_Rect sample{(130-16)*2 + (left ? 26 : 30), (140-29)*2 + (left ? 20 : 17), 1, 1};
        std::array<std::uint8_t, 4> rgba{};
        ASSERT_EQ(SDL_RenderReadPixels(renderer.get(), &sample, SDL_PIXELFORMAT_RGBA32, rgba.data(), 4), 0);
        EXPECT_GT(static_cast<int>(rgba[0]), 210);
        EXPECT_LT(static_cast<int>(rgba[0]), 230);
        EXPECT_EQ(rgba[0], rgba[1]);
        EXPECT_EQ(rgba[1], rgba[2]);
    }
}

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
