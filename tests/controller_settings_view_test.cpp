#include "platform/window.hpp"
#include "view/controller_settings_view.hpp"

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <gtest/gtest.h>
#include <algorithm>
#include <cstdint>

namespace speedball {
namespace {
TEST(ControllerSettingsView, DisplaysActivityAndControlsInsideTheViewport)
{
    constexpr Size output{640,480};
    const std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)> surface(
        SDL_CreateRGBSurfaceWithFormat(0, output.width, output.height, 32, SDL_PIXELFORMAT_RGBA32), SDL_FreeSurface);
    ASSERT_TRUE(surface);
    const std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateSoftwareRenderer(surface.get()), SDL_DestroyRenderer);
    ASSERT_TRUE(renderer);
    const std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> scene(
        SDL_CreateTexture(renderer.get(), SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, 640, 360), SDL_DestroyTexture);
    ASSERT_TRUE(scene);
    ControllerSettingsView view(*renderer);
    ControllerSettingsFrame frame{};
    frame.devices = {{123, "Virtual Controller", 0, "LEFT BUMPER"}};
    frame.binding_labels = {"BOTTOM FACE", "LEFT FACE"};
    frame.slot_status = "EDITING SAVED SLOT";
    frame.hint = "PRESS NEW BUTTON ON THE CHOSEN CONTROLLER";
    frame.capturing = true;
    ASSERT_EQ(SDL_SetRenderTarget(renderer.get(), scene.get()), 0);
    ASSERT_EQ(SDL_RenderSetScale(renderer.get(), 2, 2), 0);
    SDL_SetRenderDrawColor(renderer.get(), 0, 0, 0, 255);
    SDL_RenderClear(renderer.get());
    view.draw(frame);
    ASSERT_EQ(SDL_SetRenderTarget(renderer.get(), nullptr), 0);
    ASSERT_EQ(SDL_RenderSetScale(renderer.get(), 1, 1), 0);
    const auto contains = [&](SDL_Rect rect, std::array<std::uint8_t,4> color) {
        std::vector<std::uint8_t> pixels(rect.w*rect.h*4);
        EXPECT_EQ(SDL_RenderReadPixels(renderer.get(), &rect, SDL_PIXELFORMAT_RGBA32, pixels.data(), rect.w*4), 0);
        for (std::size_t i = 0; i < pixels.size(); i += 4)
            if (std::equal(color.begin(), color.end(), pixels.begin()+i)) return true;
        return false;
    };
    for (int height : {480,360}) {
        const Rect fit = fit_viewport({output.width,height}, {320,180});
        const SDL_Rect dest{fit.x,fit.y,fit.width,fit.height};
        SDL_SetRenderDrawColor(renderer.get(), 0, 0, 0, 255);
        SDL_RenderClear(renderer.get());
        ASSERT_EQ(SDL_RenderCopy(renderer.get(), scene.get(), nullptr, &dest), 0);
        EXPECT_TRUE(contains({fit.x,fit.y,fit.width,fit.height/2}, {80,255,124,255}));
        EXPECT_TRUE(contains({fit.x,fit.y+fit.height*9/10,fit.width,fit.height/10}, {167,163,184,255}));
    }
}
}
}
