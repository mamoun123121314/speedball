#include "view/png_image.hpp"

#include <fstream>
#include <iterator>
#include <stdexcept>
#include <png.h>

namespace speedball {

PngImage read_png(const std::filesystem::path& path, int width, int height)
{
    std::ifstream pixels(path, std::ios::binary);
    if (!pixels) throw std::runtime_error("Cannot open " + path.string());
    const std::vector<char> encoded{std::istreambuf_iterator<char>(pixels), {}};
    struct Image {
        png_image data{};
        ~Image() { png_image_free(&data); }
    } image;
    image.data.version = PNG_IMAGE_VERSION;
    if (!png_image_begin_read_from_memory(&image.data, encoded.data(), encoded.size()))
        throw std::runtime_error(path.string() + ": " + image.data.message);
    if (image.data.width != static_cast<unsigned>(width) || image.data.height != static_cast<unsigned>(height))
        throw std::runtime_error(path.string() + ": unexpected PNG dimensions");
    image.data.format = PNG_FORMAT_RGBA;
    PngImage result{width, height, std::vector<std::uint8_t>(PNG_IMAGE_SIZE(image.data))};
    if (!png_image_finish_read(&image.data, nullptr, result.rgba.data(), 0, nullptr))
        throw std::runtime_error(path.string() + ": " + image.data.message);
    return result;
}

}
