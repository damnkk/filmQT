#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace film {
enum class PixelFormat { Gray8, RGB8 };

struct Image {
    int width, height;
    PixelFormat format;
    std::size_t rowBytes;
    std::vector<std::uint8_t> pixels;
};
using ImagePtr = std::shared_ptr<const Image>;

// UTF-8 path. Throws std::runtime_error on decode failure.
ImagePtr loadImage(const std::string &path);
}
