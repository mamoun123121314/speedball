#pragma once

#include <filesystem>
#include <functional>
#include "platform/input.hpp"

struct SDL_Renderer;

namespace Hazel { class Layer; }

namespace speedball {

struct Size { int width; int height; };

struct Rect {
    int x{};
    int y{};
    int width{};
    int height{};
    bool operator==(const Rect&) const = default;
};

Rect fit_viewport(Size drawable, Size arena);
void check_window_icon(const std::filesystem::path& icon_path);
int run_game(Hazel::Layer& layer, Size window_size, const std::filesystem::path& icon_path,
             const std::function<bool(SDL_Renderer&, Size)>& draw,
             const std::function<void()>& release, const InputSink& input = {});

}
