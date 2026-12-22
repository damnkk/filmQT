#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace film {
enum class PixelFormat { Gray8, RGB8 };

struct DecodedImage {
    int width, height;
    PixelFormat format;
    std::size_t rowBytes;
    std::vector<std::uint8_t> pixels;
};

// UTF-8 path. Throws std::runtime_error on decode failure.
DecodedImage loadImage(const std::string &path);
}
