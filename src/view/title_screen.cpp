#include "view/title_screen.hpp"
#include "view/pixel_text.hpp"

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace speedball {
namespace {
constexpr Size title_size{1280, 720};
using Texture = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;

Texture upload(SDL_Renderer& renderer, const PngImage& image)
{
    Texture texture(SDL_CreateTexture(&renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC,
                                      image.width, image.height), SDL_DestroyTexture);
    if (!texture || SDL_UpdateTexture(texture.get(), nullptr, image.rgba.data(), image.width*4) < 0 ||
        SDL_SetTextureScaleMode(texture.get(), SDL_ScaleModeNearest) < 0)
        throw std::runtime_error(SDL_GetError());
    return texture;
}
}

TitleAnimation load_title_animation(const std::filesystem::path& root)
{
    const auto path = root / "animation.json";
    try {
        std::ifstream manifest(path);
        const auto json = nlohmann::json::parse(manifest);
        const auto& size = json.at("frameSize");
        TitleAnimation animation{{size.at("w"), size.at("h")}, {}, json.at("loopDurationMs")};
        const auto& frames = json.at("frames");
        if (animation.size.width != title_size.width || animation.size.height != title_size.height ||
            !json.at("loop").get<bool>() || !frames.is_array() || frames.size() != 4 || json.at("frameCount") != frames.size())
            throw std::runtime_error("expected four looping 1280x720 frames");
        std::int64_t total = 0;
        for (const auto& frame : frames) {
            TitleFrame entry{frame.at("file").get<std::string>(), {frame.at("x"), frame.at("y"), frame.at("w"), frame.at("h")},
                             frame.at("durationMs")};
            const Rect r = entry.atlas_rect;
            if (r.width != animation.size.width || r.height != animation.size.height ||
                (r.x != 0 && r.x != r.width) || (r.y != 0 && r.y != r.height) || entry.duration_ms <= 0)
                throw std::runtime_error("invalid frame rectangle or duration");
            total += entry.duration_ms;
            animation.frames.push_back(std::move(entry));
        }
        if (total != animation.loop_ms) throw std::runtime_error("frame durations do not match loop duration");
        return animation;
    } catch (const std::exception& error) {
        throw std::runtime_error(path.string() + ": " + error.what());
    }
}

PngImage load_title_fallback(const std::filesystem::path& root)
{
    return read_png(root / "title-screen.png", title_size.width, title_size.height);
}

std::size_t title_frame_at(const TitleAnimation& animation, double elapsed_ms)
{
    if (animation.loop_ms <= 0 || !std::isfinite(elapsed_ms) || elapsed_ms <= 0) return 0;
    double within_loop = std::fmod(elapsed_ms, animation.loop_ms);
    for (std::size_t i = 0; i < animation.frames.size(); ++i) {
        if (within_loop < animation.frames[i].duration_ms) return i;
        within_loop -= animation.frames[i].duration_ms;
    }
    return 0;
}

struct TitleScreen::Impl {
    SDL_Renderer& renderer;
    TitleAnimation animation{title_size, {}, 0};
    std::vector<Texture> textures;
};

TitleScreen::TitleScreen(SDL_Renderer& renderer, const std::filesystem::path& root)
    : impl_(new Impl{renderer})
{
    try {
        impl_->animation = load_title_animation(root);
        const auto size = impl_->animation.size;
        for (const auto& frame : impl_->animation.frames)
            impl_->textures.push_back(upload(renderer, read_png(root / frame.filename, size.width, size.height)));
    } catch (const std::exception& error) {
        std::cerr << "Using static title: " << error.what() << '\n';
        impl_->animation = {title_size, {}, 0};
        impl_->textures.clear();
        impl_->textures.push_back(upload(renderer, load_title_fallback(root)));
    }
}

TitleScreen::~TitleScreen() = default;

void TitleScreen::draw(Size output, double elapsed_ms, Mode mode)
{
    constexpr Size ui{320, 180};
    const auto fit = fit_viewport(output, impl_->animation.size);
    SDL_Rect destination{fit.x, fit.y, fit.width, fit.height};
    auto* renderer = &impl_->renderer;
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    const auto index = title_frame_at(impl_->animation, elapsed_ms);
    SDL_RenderCopy(renderer, impl_->textures[index].get(), nullptr, &destination);
    const auto text = [&](int cx, int y, std::string_view label, SDL_Color ink, float scale = 1.f) {
        SDL_SetRenderDrawColor(renderer, ink.r, ink.g, ink.b, 255);
        float x = cx - (static_cast<int>(label.size()) * 4 - 1) * scale / 2;
        const auto pixel_x = [&](float position) { return fit.x + static_cast<int>(std::lround(position * fit.width / ui.width)); };
        const auto pixel_y = [&](float position) { return fit.y + static_cast<int>(std::lround(position * fit.height / ui.height)); };
        for (char ch : label) {
            const auto glyph = pixel_glyph(ch);
            if (!glyph.empty()) {
                for (int row = 0; row < 5; ++row)
                    for (int col = 0; col < 3; ++col)
                        if ((glyph[row] - '0') & (4 >> col)) {
                            const int x0 = pixel_x(x + col*scale);
                            const int x1 = pixel_x(x + (col + 1)*scale);
                            const int y0 = pixel_y(y + row*scale);
                            const int y1 = pixel_y(y + (row + 1)*scale);
                            const SDL_Rect pixel{x0, y0, x1-x0, y1-y0};
                            SDL_RenderFillRect(renderer, &pixel);
                        }
            }
            x += 4*scale;
        }
    };
    constexpr SDL_Color selected{212, 144, 255, 255}, dim{161, 158, 170, 255}, white{255,255,255,255};
    text(36, 170, "A/D or arrows", dim);
    text(65, 170, "<", white);
    text(88, 168, mode == Mode::OneVsOne ? "[1v1]" : "1v1", mode == Mode::OneVsOne ? selected : dim, 1.7f);
    text(232, 168, mode == Mode::TwoVsTwo ? "[2v2]" : "2v2", mode == Mode::TwoVsTwo ? selected : dim, 1.7f);
    text(255, 170, ">", white);
    text(273, 170, "D-pad", dim);
    text(160, 174, "[press start / enter]", white);
}

}
