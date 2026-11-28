#pragma once

#include <filesystem>
#include <functional>
#include "platform/input.hpp"

struct SDL_Renderer;
struct SDL_Window;

namespace Hazel { class Layer; }

namespace speedball {

struct Size {
    int width;
    int height;
    bool operator==(const Size&) const = default;
};

enum class AspectRatio { FourByThree, SixteenByNine };
inline constexpr Size window_size_for(AspectRatio ratio)
{
    return ratio == AspectRatio::FourByThree ? Size{640, 480} : Size{960, 540};
}

struct Rect {
    int x{};
    int y{};
    int width{};
    int height{};
    bool operator==(const Rect&) const = default;
};

Rect fit_viewport(Size drawable, Size arena);
inline constexpr int min_fullscreen_width_percent = 70, max_fullscreen_width_percent = 100;
Rect fullscreen_viewport(Size desktop, AspectRatio aspect, Size scene, int width_percent = max_fullscreen_width_percent);
bool is_borderless(SDL_Window& window);
bool toggle_borderless(SDL_Window& window);
using WindowInputSink = std::function<void(LocalInputEvent, SDL_Window&)>;
void check_window_icon(const std::filesystem::path& icon_path);
int run_game(Hazel::Layer& layer, Size window_size, const std::filesystem::path& icon_path,
             const std::function<bool(SDL_Renderer&, Size)>& draw,
             const std::function<void()>& release, const WindowInputSink& input = {},
             const std::function<Size()>& preferred_size = {});

}
