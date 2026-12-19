#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

struct Image {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> pixels;

    std::uint8_t& at(int x, int y) {
        return pixels[static_cast<std::size_t>(y) * width + x];
    }

    const std::uint8_t& at(int x, int y) const {
        return pixels[static_cast<std::size_t>(y) * width + x];
    }
};
