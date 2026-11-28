#include "view/arena_view.hpp"
#include "view/sprites.hpp"
#include "view/setup_view.hpp"
#include "view/pixel_text.hpp"
#include "match/arena.hpp"

#define SDL_MAIN_HANDLED
#include <SDL.h>

#include <cmath>
#include <stdexcept>
#include <string_view>
#include <algorithm>
#include <utility>
#include <vector>

namespace speedball {
namespace {
using Texture = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;
constexpr SDL_Color purple{191, 84, 255, 255}, green{80, 255, 124, 255}, white{229, 230, 234, 255};
constexpr std::size_t kurt = static_cast<std::size_t>(Character::Kurt);
}

struct ArenaView::Impl {
    SDL_Renderer& renderer;
    PixelFont font;
    std::array<SpriteSheet, 8> sheets;
    std::vector<Texture> sprites;
    std::array<Texture, 2> kurt_gameplay{{{nullptr, SDL_DestroyTexture}, {nullptr, SDL_DestroyTexture}}};
    Texture smoke{nullptr, SDL_DestroyTexture};
    Texture jump_circle{nullptr, SDL_DestroyTexture};
    Texture dot{nullptr, SDL_DestroyTexture};

    Texture texture(int w, int h, const void* rgba)
    {
        Texture t{SDL_CreateTexture(&renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h), SDL_DestroyTexture};
        if (!t || SDL_UpdateTexture(t.get(), nullptr, rgba, w * 4) < 0 ||
            SDL_SetTextureBlendMode(t.get(), SDL_BLENDMODE_BLEND) < 0 ||
            SDL_SetTextureScaleMode(t.get(), SDL_ScaleModeNearest) < 0)
            throw std::runtime_error(SDL_GetError());
        return t;
    }
};

ArenaView::ArenaView(SDL_Renderer& renderer, const std::filesystem::path& assets)
    : impl_(new Impl{renderer, PixelFont(renderer), load_sheets(assets), {}})
{
    for (std::size_t i = 0; i < impl_->sheets.size(); ++i) {
        auto& sheet = impl_->sheets[i];
        impl_->sprites.push_back(impl_->texture(sheet.width, sheet.height, sheet.rgba.data()));
        if (i / 2 == kurt) {
            // Average each 2×2 block so thin lens outlines survive at gameplay resolution.
            // Weight color by alpha so transparent padding doesn't darken the silhouette.
            // Tighten the blended edges without reverting to point sampling or altering the purple palette.
            const auto sharpen_coverage = [](int level) {
                return static_cast<std::uint8_t>(std::clamp(level + (level-128)/2, 0, 255));
            };
            const int width = sheet.width / 2, height = sheet.height / 2;
            std::vector<std::uint8_t> reduced(width * height * 4);
            for (int y = 0; y < height; ++y) {
                for (int x = 0; x < width; ++x) {
                    std::array<int, 3> color{};
                    int alpha = 0;
                    for (int dy = 0; dy < 2; ++dy) {
                        for (int dx = 0; dx < 2; ++dx) {
                            const auto* pixel = &sheet.rgba[((2*y+dy)*sheet.width + 2*x+dx)*4];
                            alpha += pixel[3];
                            for (int c = 0; c < 3; ++c) color[c] += pixel[c]*pixel[3];
                        }
                    }
                    auto* pixel = &reduced[(y*width + x)*4];
                    pixel[3] = sharpen_coverage((alpha + 2) / 4);
                    if (alpha > 0) {
                        const bool neutral = color[0] == color[1] && color[1] == color[2];
                        for (int c = 0; c < 3; ++c) {
                            const int level = (color[c] + alpha/2) / alpha;
                            pixel[c] = neutral ? sharpen_coverage(level) : level;
                        }
                    }
                }
            }
            impl_->kurt_gameplay[i % 2] = impl_->texture(width, height, reduced.data());
        }
        std::vector<std::uint8_t>{}.swap(sheet.rgba);
    }
    std::array<std::uint8_t, 64 * 64 * 4> smoke{}, jump_circle{}, dot{};
    for (int y = 0; y < 64; ++y) {
        for (int x = 0; x < 64; ++x) {
            const float d = std::hypot((x - 31.5f) / 32, (y - 31.5f) / 32);
            const int i = (y * 64 + x) * 4;
            for (int c = 0; c < 3; ++c) {
                smoke[i + c] = 155;
                dot[i + c] = jump_circle[i + c] = 255;
            }
            const float cloud = 0.55f + 0.22f * std::sin(x * .47f + y * .31f) + .18f * std::cos(y * .72f - x * .24f);
            smoke[i + 3] = static_cast<std::uint8_t>(145 * std::max(0.f, 1 - d) * cloud);
            const float rim = std::clamp(1.f - std::abs(d - .92f)/.06f, 0.f, 1.f);
            const float edge = std::clamp((1.f - d)/.05f, 0.f, 1.f);
            const int grain = (x * 19 ^ y * 31) % 21;
            jump_circle[i + 3] = static_cast<std::uint8_t>(edge * (66 + 32*d + grain + 84*rim));
            dot[i + 3] = d < .92f ? 255 : 0;
        }
    }
    impl_->smoke = impl_->texture(64, 64, smoke.data());
    impl_->jump_circle = impl_->texture(64, 64, jump_circle.data());
    impl_->dot = impl_->texture(64, 64, dot.data());
}

ArenaView::~ArenaView() = default;

void ArenaView::draw_frame(const ArenaFrame& frame)
{
    auto* r = &impl_->renderer;
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    const auto fill = [r](SDL_Color c, int x, int y, int w, int h) {
        SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
        const SDL_Rect box{x, y, w, h};
        SDL_RenderFillRect(r, &box);
    };
    const auto effect = [r](SDL_Texture* texture, SDL_Color c, int x, int y, int w, int h) {
        SDL_SetTextureColorMod(texture, c.r, c.g, c.b);
        SDL_SetTextureAlphaMod(texture, c.a);
        const SDL_Rect box{x, y, w, h};
        SDL_RenderCopy(r, texture, nullptr, &box);
    };
    const auto hud_text = [&](int x, int y, std::string_view text, SDL_Color ink) {
        impl_->font.draw(x, y, text, ink);
    };
    constexpr SDL_Color ember{255, 104, 44, 255}, flame_tip{255, 218, 101, 255}, gray{110,110,110,255};
    for (int x : {-5, 268}) {
        for (int i = 0; i < 4; ++i)
            effect(impl_->smoke.get(), {255, 255, 255, 170}, x + (i % 2) * 6, 65 + i * 8, 56, 70);
    }
    constexpr int left = static_cast<int>(arena::field.left), right = static_cast<int>(arena::field.right);
    constexpr int top = arena::height - static_cast<int>(arena::field.top);
    constexpr int bottom = arena::height - static_cast<int>(arena::field.bottom);
    constexpr int portal_left = static_cast<int>(arena::portal_left), portal_right = static_cast<int>(arena::portal_right);
    constexpr int goal_top = arena::height - static_cast<int>(arena::goal_top);
    constexpr int goal_bottom = arena::height - static_cast<int>(arena::goal_bottom);
    for (int y : {top, bottom}) {
        fill(white, left, y, portal_left - left, 1);
        fill(white, portal_right, y, right - portal_right + 1, 1);
    }
    for (int x : {left, right}) {
        fill(white, x, top, 1, goal_top - top);
        fill(white, x, goal_bottom, 1, bottom - goal_bottom);
        fill(x == left ? green : purple, x, goal_top, 2, goal_bottom - goal_top);
    }
    const auto grass = [&](int x, int y, int width) {
        for (int i = 2; i < width; i += 3)
            fill(white, x + i, y - 1 - i % 2, 1, 1 + i % 2);
    };
    for (const auto& platform : arena::platforms) {
        const SDL_Rect p{static_cast<int>(platform.left), arena::height - static_cast<int>(platform.top),
                         static_cast<int>(platform.right - platform.left), static_cast<int>(platform.top - platform.bottom)};
        SDL_SetRenderDrawColor(r, white.r, white.g, white.b, white.a);
        SDL_RenderDrawRect(r, &p);
        grass(p.x, p.y, p.w);
    }
    grass(left, bottom, portal_left - left);
    grass(portal_right, bottom, right - portal_right);
    for (int team = 0; team < 2; ++team) {
        const int x = team == 0 ? 13 : 301;
        const SDL_Color color = team == 0 ? purple : green;
        fill(white, x, 23, 6, 4);
        fill(white, x + 1, 27, 4, 2);
        fill({0,0,0,255}, x + 1, 24, 1, 1);
        fill({0,0,0,255}, x + 4, 24, 1, 1);
        for (int i = 0; i < 3; ++i)
            fill(i < frame.meters[team] ? color : SDL_Color{59, 59, 59, 255}, x, 32 + 8 * i, 6, 6);
    }
    std::array<int, 2> team_badges{};
    for (int i = 0; i < frame.seat_count; ++i) {
        const auto& p = frame.seats[i];
        if (p.player_number <= 0) continue;
        const int x = p.right_team ? 275 : 25;
        const int y = 30 + 13 * team_badges[p.right_team]++;
        const SDL_Color hot = frame.heat_ready[i] ? ember : gray;
        const SDL_Color rim = frame.heat_ready[i] ? (p.right_team ? green : purple) : gray;
        fill({0,0,0,230}, x-2, y-1, 21, 11);
        constexpr std::array flame{0b0001000, 0b0011000, 0b0011100, 0b0111010, 0b0111110,
                                   0b1111111, 0b1111111, 0b0111110, 0b0011100};
        for (int row = 0; row < 9; ++row)
            for (int col = 0; col < 7; ++col)
                if (flame[row] & (64 >> col)) fill(hot, x+col, y+row, 1, 1);
        if (frame.heat_ready[i]) fill(flame_tip, x+3, y+5, 1, 3);
        const char number[]{'P', static_cast<char>('0' + p.player_number)};
        hud_text(x+9, y+2, std::string_view(number, 2), rim);
    }
    if (std::ranges::any_of(frame.heat_ready, [](bool ready) { return ready; }))
        hud_text(108, 2, "POWER: F / KP0 / PAD X", flame_tip);
    for (const auto& circle : frame.jump_circles) {
        const float opacity = std::clamp(1.f - circle.age/jump_circle_lifetime, 0.f, 1.f);
        if (opacity == 0) continue;
        const SDL_Color color = circle.right_team ? green : purple;
        constexpr int diameter = 22;
        effect(impl_->jump_circle.get(), {color.r, color.g, color.b, static_cast<Uint8>(255*opacity)},
               static_cast<int>(circle.x) - diameter/2, static_cast<int>(circle.y) - diameter/2, diameter, diameter);
    }
    for (int i = 0; i < frame.seat_count; ++i) {
        const SeatPose p = frame.seats[i];
        const int x = static_cast<int>(p.x), y = static_cast<int>(p.y);
        const SDL_Color color = p.right_team ? green : purple;
        const bool defending = p.right_team == frame.defending_right;
        if (defending && frame.dissolve >= 1) continue;
        const bool aiming = frame.power_aim && frame.power_aim->seat == i;
        if (aiming || frame.fire_seconds[i] > 0) {
            for (int spark = 0; spark < 11; ++spark) {
                const float age = std::fmod(frame.time * 2.6f + spark * .197f, 1.f);
                const int fx = x + (spark * 7 % 23 - 11);
                const int fy = y-6 - static_cast<int>(age*27);
                const int size = 1 + static_cast<int>((1-age)*4);
                effect(impl_->dot.get(), age < .35f ? flame_tip : ember, fx, fy, size, size+2);
            }
            if (!aiming) {
                const int timer_x = std::clamp(x+12, 5, arena::width-11);
                const int timer_y = std::clamp(y-26, 5, arena::height-11);
                fill({0,0,0,220}, timer_x-2, timer_y-2, 7, 9);
                hud_text(timer_x, timer_y, std::to_string(frame.fire_seconds[i]), flame_tip);
            }
        }
        if (p.airborne && !(defending && frame.dissolve > 0)) {
            for (int j = 7; j >= 0; --j) {
                const int size = 2 + (7-j) / 2;
                effect(impl_->dot.get(), {color.r, color.g, color.b, static_cast<Uint8>(175 - 20*j)},
                       x + (p.left ? 1 : -1) * (j * 3 + 5), y + j * 2 - 15, size, size);
            }
        }
        if (defending && frame.dissolve > .18f) {
            for (int j = 0; j < 28; ++j) {
                const float burst = (frame.dissolve - .18f) / .82f;
                const int dx = static_cast<int>((j % 9 - 4) * (1 + 9 * burst));
                const int dy = static_cast<int>((j % 7 - 3) * (3 + 8 * burst) + 18 * burst * burst);
                fill({255, 45, 65, static_cast<Uint8>(255 * (1-burst))}, x + dx, y - 15 + dy, 1 + j % 3, 2);
            }
            if (frame.dissolve >= .58f) continue;
        }
        const std::size_t sheet_index = p.character * 2 + p.left;
        const auto& sheet = impl_->sheets[sheet_index];
        const bool is_kurt = p.character == kurt;
        auto* sprite = is_kurt ? impl_->kurt_gameplay[p.left].get() : impl_->sprites[sheet_index].get();
        const Rect f = sheet.frames[p.frame];
        const int divisor = is_kurt ? 2 : 1;
        const SDL_Rect from{f.x/divisor, f.y/divisor, f.width/divisor, f.height/divisor};
        const SDL_Rect to{x-sheet.anchor_x/4, y-sheet.anchor_y/4, 32, 32};
        const bool dying = defending && frame.dissolve > 0;
        const bool flash = dying && frame.dissolve < .18f && static_cast<int>(frame.dissolve * 28) % 2 == 0;
        SDL_SetTextureColorMod(sprite, 255, dying ? (flash ? 135 : 45) : 255, dying ? (flash ? 145 : 65) : 255);
        SDL_SetTextureAlphaMod(sprite, dying ? static_cast<Uint8>(255 * std::clamp((.58f-frame.dissolve)/.4f, 0.f, 1.f)) : 255);
        SDL_RenderCopy(r, sprite, &from, &to);
        if (p.player_number > 0 && !dying) {
            const int badge_y = std::max(3, y - 34);
            fill({0,0,0,220}, x-5, badge_y-1, 10, 7);
            const char label[]{'P', static_cast<char>('0' + p.player_number)};
            hud_text(x-4, badge_y, std::string_view(label, 2), color);
        }
    }
    const int bx = static_cast<int>(frame.ball_x), by = static_cast<int>(frame.ball_y);
    effect(impl_->dot.get(), white, bx - 4, by - 4, 8, 8);
    effect(impl_->dot.get(), {10,10,12,255}, bx - 3, by - 3, 6, 6);
    if (frame.power_aim) {
        const auto& aim = *frame.power_aim;
        const float ox = std::clamp(frame.ball_x, 4.f, arena::width-5.f);
        const float oy = std::clamp(frame.ball_y, 4.f, arena::height-5.f);
        float length = 25;
        if (aim.dx > 0) length = std::min(length, (arena::width-5.f-ox)/aim.dx);
        else if (aim.dx < 0) length = std::min(length, (4.f-ox)/aim.dx);
        if (aim.dy > 0) length = std::min(length, (arena::height-5.f-oy)/aim.dy);
        else if (aim.dy < 0) length = std::min(length, (4.f-oy)/aim.dy);
        const float tx = ox + length*aim.dx, ty = oy + length*aim.dy;
        const float start = std::min(5.f, length);
        SDL_SetRenderDrawColor(r, flame_tip.r, flame_tip.g, flame_tip.b, 255);
        SDL_RenderDrawLineF(r, ox+start*aim.dx, oy+start*aim.dy, tx, ty);
        const float head = std::min(5.f, length);
        SDL_RenderDrawLineF(r, tx, ty, tx-head*aim.dx-3*aim.dy, ty-head*aim.dy+3*aim.dx);
        SDL_RenderDrawLineF(r, tx, ty, tx-head*aim.dx+3*aim.dy, ty-head*aim.dy-3*aim.dx);
        const auto& p = frame.seats[aim.seat];
        const int x = std::clamp(static_cast<int>(p.x) + (p.left ? 12 : -23), 5, arena::width-17);
        const int y = std::clamp(static_cast<int>(p.y)-25, 5, arena::height-11);
        fill({0,0,0,245}, x-2, y-2, 15, 9);
        hud_text(x, y, std::to_string(aim.seconds_left) + "s", flame_tip);
    }
    if (frame.quip) {
        const Quip quip = *frame.quip;
        const SeatPose p = frame.seats[quip.seat];
        const int direction = p.left ? -1 : 1;
        const int mouth_x = std::clamp(static_cast<int>(p.x) + direction*5, 4, arena::width-5);
        const int mouth_y = std::clamp(static_cast<int>(p.y)-21, 4, arena::height-5);
        constexpr std::size_t preferred_columns = 22;
        std::array<std::string_view, 2> lines{quip.text, {}};
        if (quip.text.size() > preferred_columns) {
            if (const auto split = quip.text.rfind(' ', preferred_columns); split != std::string_view::npos)
                lines = {quip.text.substr(0, split), quip.text.substr(split + 1)};
        }
        const int height = lines[1].empty() ? 12 : 19;
        const int width = static_cast<int>(std::max(lines[0].size(), lines[1].size()))*4 + 7;
        const int x = std::clamp(p.left ? mouth_x-width-5 : mouth_x+5, 4, arena::width-width-4);
        const bool above = mouth_y >= height+12;
        const int y = above ? mouth_y-height-7 : mouth_y+9;
        const int tail_x = std::clamp(mouth_x + direction*5, x+3, x+width-4);
        const int tail_y = above ? y+height-1 : y;
        const SDL_Color team = p.right_team ? green : purple;
        SDL_SetRenderDrawColor(r, team.r, team.g, team.b, 255);
        SDL_RenderDrawLine(r, mouth_x, mouth_y, tail_x, tail_y);
        SDL_RenderDrawLine(r, mouth_x, mouth_y, tail_x+direction, tail_y);
        fill(team, x, y, width, height);
        fill({18,16,22,255}, x+1, y+1, width-2, height-2);
        int baseline = y+4;
        for (const auto line : lines) {
            hud_text(x+4, baseline, line, white);
            baseline += 7;
        }
    }
    if (!frame.banner.empty()) {
        const bool blood = frame.banner_drip >= 0;
        const SDL_Color red{255, 53, 72, 255}, drip{156, 13, 31, 255};
        const auto line_count = 1 + std::ranges::count(frame.banner, '\n');
        const bool long_quote = frame.death_quote && line_count > 2;
        constexpr int rose_size = 11;
        const int pitch = frame.death_quote ? (long_quote ? 30 : 31) : blood ? 25 : 14;
        const int panel_height = frame.death_quote
            ? static_cast<int>(line_count) * pitch + (frame.rose ? 43 : 30)
            : blood ? (line_count > 2 ? 94 : 76) : std::max(57, static_cast<int>(line_count)*pitch + 8);
        const int panel_y = (arena::height - panel_height) / 2;
        const int panel_margin = frame.death_quote ? 4 : blood ? 31 : 77;
        fill({0,0,0,225}, panel_margin, panel_y, arena::width - 2 * panel_margin, panel_height);
        std::string_view line = frame.banner;
        int y = panel_y + 7;
        int row_number = 0;
        while (!line.empty()) {
            const auto separator = line.find('\n');
            const auto row = line.substr(0, separator);
            const bool dripping_row = blood && (frame.death_quote || row_number < 2);
            const int scale = frame.death_quote ? (long_quote ? 4 : 5) : dripping_row ? 4 : 2;
            const int horizontal_divisor = frame.death_quote ? 2 : 1;
            const float scale_x = static_cast<float>(scale) / horizontal_divisor;
            const int advance = static_cast<int>(pixel_text_advance * scale_x);
            const float width = row.empty() ? 0.f : (row.size()-1)*advance + 3*scale_x;
            const float x = (arena::width - width) / 2;
            if (dripping_row) {
                int letter_x = static_cast<int>(x);
                for (std::size_t i = 0; i < row.size(); ++i, letter_x += advance) {
                    if (row[i] == ' ' || (i + row_number) % 3 != 0) continue;
                    const float delay = static_cast<float>((i * 7) % 5) * .085f;
                    const int length = static_cast<int>(std::max(0.f, frame.banner_drip - delay) * (5 + (i % 4) * 2));
                    if (length > 0) {
                        const int drip_x = letter_x + scale / horizontal_divisor;
                        const int drip_width = 2 / horizontal_divisor;
                        fill(drip, drip_x, y+4*scale, drip_width, length + scale);
                        fill(drip, drip_x-1, y+5*scale+length-2, drip_width + 2, 3);
                    }
                }
            }
            impl_->font.draw(x, y, row, dripping_row ? red : white, scale_x, scale);
            y += blood && !frame.death_quote && row_number >= 2 ? 12 : pitch;
            ++row_number;
            if (separator == std::string_view::npos) break;
            line.remove_prefix(separator + 1);
        }
        if (frame.rose) {
            constexpr std::array<std::string_view, 11> rose{
                "...RRRR....", "..RrrrrR...", ".RRrRRrRR..", ".RrrRRrrR..", "..RRrrRR...",
                "....GG.....", "....GG..G..", "....GGGG...", "..GGGG.....", "....GG.....", "....G......"};
            const int x = arena::width / 2 - rose_size;
            for (int iy = 0; iy < rose_size; ++iy)
                for (int ix = 0; ix < rose_size; ++ix) {
                    const char pixel = rose[iy][ix];
                    if (pixel != '.')
                        fill(pixel == 'G' ? SDL_Color{50, 184, 88, 255} : pixel == 'R' ? red : drip,
                             x + ix * 2, y + iy * 2, 2, 2);
                }
        }
    }
}

void ArenaView::draw_setup(const SetupFrame& frame)
{
    auto* r = &impl_->renderer;
    constexpr SDL_Color panel{22, 22, 27, 255}, muted{150, 149, 164, 255}, black{0,0,0,255};
    const auto fill = [r](Rect bounds, SDL_Color c) {
        SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
        const SDL_Rect box{bounds.x, bounds.y, bounds.width, bounds.height};
        SDL_RenderFillRect(r, &box);
    };
    const auto text = [&](int x, int y, int scale, std::string_view label, SDL_Color ink) {
        impl_->font.draw(x, y, label, ink, scale, scale);
    };
    text(8, 3, 2, "CHOOSE CHARACTER", white);
    text(284, 3, 2, frame.mode == Mode::OneVsOne ? "1v1" : "2v2", muted);
    for (std::size_t i = 0; i < frame.cards.size(); ++i) {
        const auto& card = frame.cards[i];
        fill(card.bounds, panel);
        fill({card.bounds.x, card.bounds.y, card.bounds.width, 1}, muted);
        const auto f = impl_->sheets[i*2].frames[0];
        const SDL_Rect src{f.x, f.y, f.width, f.height};
        const auto p = card.portrait;
        const SDL_Rect dst{p.x,p.y,p.width,p.height};
        auto* texture = impl_->sprites[i*2].get();
        SDL_SetTextureColorMod(texture, 255, 255, 255);
        SDL_SetTextureAlphaMod(texture, 255);
        SDL_RenderCopy(r, texture, &src, &dst);
        text(card.description_bounds.x, card.bounds.y + 2, 2, card.name, white);
        constexpr SDL_Color bio_ink{215, 213, 225, 255};
        float y = static_cast<float>(card.description_bounds.y);
        for (const auto line : card.description_lines) {
            impl_->font.draw(card.description_bounds.x, y, line, bio_ink, bio_character_width / pixel_text_advance);
            y += bio_line_pitch;
        }
        for (int j = 0; j < card.badge_count; ++j) {
            const auto& badge = card.badges[j];
            const SDL_Color team = badge.team == Side::Left ? purple : green;
            if (badge.locked) fill(badge.bounds, team);
            else fill({badge.bounds.x, badge.bounds.y, badge.bounds.width, 1}, team);
            text(badge.bounds.x + 3, badge.bounds.y + 2, 1, badge.label, badge.locked ? black : team);
        }
    }
    for (int i = 0; i < 4; ++i)
        text(6 + i % 2 * 157, 162 + i / 2 * 6, 1, frame.seat_status[i], white);
    if (frame.ready) text(249, 168, 1, "START MATCH", green);
    text(6, 174, 1, "WASD SPACE Q E / ARROWS ENTER BKSP RSHIFT / DPAD A B START", muted);
    if (frame.ready) text(247, 174, 1, "E/RSHIFT/START", green);
}

}
