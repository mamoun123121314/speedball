#include "view/sprites.hpp"
#include "view/png_image.hpp"

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>
#include <utility>

namespace speedball {

std::array<SpriteSheet, 8> load_sheets(const std::filesystem::path& root)
{
    std::array<SpriteSheet, 8> sheets;
    std::size_t index = 0;
    for (const std::string character : {"01-leather-jacket", "02-spiked-hair", "03-oval-glasses", "04-tank-top"}) {
        for (const char* facing : {"right", "left"}) {
            SpriteSheet& sheet = sheets[index++];
            const auto stem = root / character / "sheets" / (character + '-' + facing);
            try {
                std::ifstream metadata(stem.string() + ".json");
                const auto json = nlohmann::json::parse(metadata);
                const auto& pivot = json.at("pivotPixels");
                sheet.anchor_x = pivot.at("x");
                sheet.anchor_y = pivot.at("y");
                if (sheet.anchor_x != 64 || sheet.anchor_y != 116)
                    throw std::runtime_error("unexpected foot anchor");
                const auto& frames = json.at("frames");
                if (!frames.is_object() || frames.size() != sheet.frames.size())
                    throw std::runtime_error("expected 24 frames");
                std::size_t frame_index = 0;
                for (const auto& item : frames) {
                    const auto& f = item.at("frame");
                    Rect r{f.at("x"), f.at("y"), f.at("w"), f.at("h")};
                    if (r.width != 128 || r.height != 128 || r.x < 0 || r.x > 640 || r.y < 0 || r.y > 384 ||
                        r.x % 128 || r.y % 128)
                        throw std::runtime_error("invalid frame rectangle");
                    sheet.frames[frame_index++] = r;
                }
                std::ranges::sort(sheet.frames, {}, [](Rect r) { return r.y * 768 + r.x; });
                for (std::size_t i = 0; i < sheet.frames.size(); ++i)
                    if (sheet.frames[i].x != static_cast<int>(i % 6) * 128 || sheet.frames[i].y != static_cast<int>(i / 6) * 128)
                        throw std::runtime_error("duplicate or missing grid cell");

                auto pixels = read_png(stem.string() + ".png", 768, 512);
                sheet.width = pixels.width;
                sheet.height = pixels.height;
                sheet.rgba = std::move(pixels.rgba);
            } catch (const std::exception& error) {
                throw std::runtime_error(stem.string() + " (.png/.json): " + error.what());
            }
        }
    }
    return sheets;
}

}
