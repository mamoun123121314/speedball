#include "match/arena.hpp"
#include "view/arena_view.hpp"
#include "view/setup_view.hpp"

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <gtest/gtest.h>
#include <cmath>

namespace speedball {
namespace {
TEST(MapView, PreviewsAndPlayingFieldsPutGoalColorsAtTheSameMouths)
{
    const std::unique_ptr<SDL_Surface, decltype(&SDL_FreeSurface)> surface(
        SDL_CreateRGBSurfaceWithFormat(0,320,180,32,SDL_PIXELFORMAT_RGBA32), SDL_FreeSurface);
    ASSERT_TRUE(surface);
    const std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateSoftwareRenderer(surface.get()),SDL_DestroyRenderer);
    ASSERT_TRUE(renderer);
    ArenaView view(*renderer,SPEEDBALL_TEST_ASSETS);
    const auto mouth_color_at = [&](int x,int y) {
        std::array<std::uint8_t,4> pixel{};
        const SDL_Rect sample{x,y,1,1};
        EXPECT_EQ(SDL_RenderReadPixels(renderer.get(),&sample,SDL_PIXELFORMAT_RGBA32,pixel.data(),4),0);
        return pixel;
    };
    const std::array<std::uint8_t,4> green{80,255,124,255}, purple{191,84,255,255};
    SetupFrame vote{};
    vote.voting = true;
    view.draw_setup(vote);
    for (int i=0;i<arena::map_count;++i) {
        const auto id = static_cast<arena::MapId>(i);
        for (const auto& mouth : arena::layout(id).goals) {
            const float mid=(mouth.low+mouth.high)/2;
            const bool h=arena::horizontal(mouth.edge);
            const float x=h ? mid : mouth.plane, y=arena::height-(h ? mouth.plane : mid);
            EXPECT_EQ(mouth_color_at(8+(i%3)*104+std::lround(x*95/320),29+(i/3)*71+std::lround(y*47/180)),mouth.green ? green : purple);
        }
    }
    for (int i=0;i<arena::map_count;++i) {
        ArenaFrame frame{};
        frame.seat_count=0;
        frame.map=static_cast<arena::MapId>(i);
        SDL_SetRenderDrawColor(renderer.get(),0,0,0,255);
        SDL_RenderClear(renderer.get());
        view.draw_frame(frame);
        for (const auto& mouth : arena::layout(frame.map).goals) {
            const int mid=static_cast<int>((mouth.low+mouth.high)/2);
            const bool h=arena::horizontal(mouth.edge);
            EXPECT_EQ(mouth_color_at(h ? mid : mouth.plane,arena::height-(h ? mouth.plane : mid)),mouth.green ? green : purple);
        }
    }
}

}
}
