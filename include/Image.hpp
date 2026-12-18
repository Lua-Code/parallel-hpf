#pragma once

#include <cstdint>
#include <vector>

using namespace std;

struct Image {
    int width = 0;
    int height = 0;
    vector<uint8_t> pixels;

    uint8_t& at(int x, int y) {
        return pixels[static_cast<size_t>(y) * width + x];
    }

    const uint8_t& at(int x, int y) const {
        return pixels[static_cast<size_t>(y) * width + x];
    }
};
