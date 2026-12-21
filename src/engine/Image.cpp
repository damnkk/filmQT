#include "Image.h"
#include <OpenImageIO/imageio.h>
#include <stdexcept>

namespace film {
ImagePtr loadImage(const std::string &path) {
    auto input = OIIO::ImageInput::open(path);
    if (!input) throw std::runtime_error(OIIO::geterror());
    const auto &spec = input->spec();
    if (spec.depth != 1 || spec.deep || spec.width <= 0 || spec.height <= 0 || spec.nchannels < 1)
        throw std::runtime_error("Expected a flat 2D image");

    const int channels = spec.nchannels < 3 ? 1 : 3;
    auto image = std::make_shared<Image>();
    image->width = spec.width;
    image->height = spec.height;
    image->format = channels == 1 ? PixelFormat::Gray8 : PixelFormat::RGB8;
    image->rowBytes = (std::size_t(spec.width) * channels + 3) & ~std::size_t(3);
    if (image->rowBytes > image->pixels.max_size() / spec.height)
        throw std::runtime_error("Image too large");
    image->pixels.resize(image->rowBytes * spec.height);
    if (!input->read_image(0, 0, 0, channels, OIIO::TypeDesc::UINT8,
                           image->pixels.data(), channels, image->rowBytes))
        throw std::runtime_error("Cannot decode image: " + input->geterror());
    return image;
}
}
