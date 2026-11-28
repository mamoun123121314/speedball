#include "view/title_screen.hpp"

#include <gtest/gtest.h>

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <algorithm>

namespace speedball {
namespace {
TEST(TitleScreen, SelectsExactManifestFrameBoundariesAndWraps)
{
    const auto animation = load_title_animation(SPEEDBALL_TEST_TITLE);
    ASSERT_EQ(animation.frames.size(), 4u);
    EXPECT_EQ(animation.size.width, 1280);
    EXPECT_EQ(animation.size.height, 720);
    EXPECT_EQ(animation.frames[3].atlas_rect, (Rect{1280,720,1280,720}));
    EXPECT_EQ(title_frame_at(animation, 0), 0u);
    EXPECT_EQ(title_frame_at(animation, 349.9), 0u);
    EXPECT_EQ(title_frame_at(animation, 350), 1u);
    EXPECT_EQ(title_frame_at(animation, 700), 2u);
    EXPECT_EQ(title_frame_at(animation, 1050), 3u);
    EXPECT_EQ(title_frame_at(animation, 1400), 0u);
    EXPECT_EQ(title_frame_at(animation, 1750), 1u);
    EXPECT_EQ(fit_viewport({960,720}, animation.size), (Rect{0,90,960,540}));
}

TEST(TitleScreen, StaticFallbackIsFullSize)
{
    const auto fallback = load_title_fallback(SPEEDBALL_TEST_TITLE);
    EXPECT_EQ(fallback.width, 1280);
    EXPECT_EQ(fallback.height, 720);
    EXPECT_EQ(fallback.rgba.size(), 1280u * 720u * 4u);
}
TEST(TitleScreen, DrawsNativeArtAndBottomPromptInsideFourByThreeBars)
{
    constexpr Size output{1280, 960};
    const std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)> surface(
        SDL_CreateRGBSurfaceWithFormat(0, output.width, output.height, 32, SDL_PIXELFORMAT_RGBA32), SDL_FreeSurface);
    ASSERT_TRUE(surface) << SDL_GetError();
    const std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateSoftwareRenderer(surface.get()), SDL_DestroyRenderer);
    ASSERT_TRUE(renderer) << SDL_GetError();
    TitleScreen view(*renderer, SPEEDBALL_TEST_TITLE);
    view.draw(fit_viewport(output, {320,180}), 350, Mode::OneVsOne, false);
    const auto read = [&](SDL_Rect rect) {
        std::vector<std::uint8_t> pixels(rect.w * rect.h * 4);
        EXPECT_EQ(SDL_RenderReadPixels(renderer.get(), &rect, SDL_PIXELFORMAT_RGBA32, pixels.data(), rect.w * 4), 0);
        return pixels;
    };
    constexpr int art_rows = 672; // Includes the characters' feet above the black footer.
    const auto drawn = read({0,120,1280,art_rows});
    const auto animation = load_title_animation(SPEEDBALL_TEST_TITLE);
    const auto source = read_png(std::filesystem::path(SPEEDBALL_TEST_TITLE) / animation.frames[1].filename, 1280, 720);
    EXPECT_TRUE(std::equal(drawn.begin(), drawn.end(), source.rgba.begin()));
    EXPECT_EQ(read({640,119,1,1}), (std::vector<std::uint8_t>{0,0,0,255}));
    EXPECT_EQ(read({640,840,1,1}), (std::vector<std::uint8_t>{0,0,0,255}));
    constexpr SDL_Rect mode_bounds{280,792,150,40};
    const auto mode = read(mode_bounds);
    const std::array<std::uint8_t, 4> highlight{212,144,255,255};
    int highlighted_rows = 0;
    for (int y = 0; y < mode_bounds.h; ++y) {
        for (int x = 0; x < mode_bounds.w; ++x) {
            if (std::equal(highlight.begin(), highlight.end(), mode.begin() + (y * mode_bounds.w + x) * 4)) {
                ++highlighted_rows;
                break;
            }
        }
    }
    EXPECT_EQ(highlighted_rows, 34); // 5 font pixels at 1.7x, rendered at 4x native output scale.
    const auto prompt = read({460,816,360,20});
    EXPECT_GT(std::ranges::count(prompt, std::uint8_t{255}), 360 * 20); // More than the opaque alpha channel.
}

}
}
