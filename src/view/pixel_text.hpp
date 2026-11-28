#pragma once

#include <string_view>

struct SDL_Color;
struct SDL_Renderer;
struct SDL_Texture;

namespace speedball {

inline constexpr float pixel_text_advance = 4;
inline constexpr float pixel_text_height = 5;

class PixelFont {
public:
    explicit PixelFont(SDL_Renderer& renderer);
    ~PixelFont();
    PixelFont(const PixelFont&) = delete;
    PixelFont& operator=(const PixelFont&) = delete;

    void draw(float x, float y, std::string_view text, SDL_Color ink,
              float scale_x = 1.f, float scale_y = 1.f) const;

private:
    SDL_Renderer& renderer_;
    SDL_Texture* atlas_;
};

}
