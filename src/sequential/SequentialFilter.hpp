#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace hpf_sequential
{

bool highPass(const std::uint8_t* pixels, int width, int height,
              int* output);

// output must have room for count bytes. thresholdValue must be in 0..255.
bool threshold(const int* filtered, std::size_t count, int thresholdValue,
               std::uint8_t* output);
}

template <class ImageT>
inline void applySequentialHPF(const ImageT& input, std::vector<int>& output)
{
    const int w = input.width;
    const int h = input.height;
    if (w <= 0 || h <= 0 ||
        input.pixels.size() != static_cast<std::size_t>(w) * h)
    {
        output.clear();
        return;
    }
    output.resize(static_cast<std::size_t>(w) * h);
    if (!hpf_sequential::highPass(input.pixels.data(), w, h, output.data()))
    {
        output.clear();
    }
}

inline void applySequentialThreshold(const std::vector<int>& filtered,
                                     std::vector<std::uint8_t>& output,
                                     int thresholdValue)
{
    output.resize(filtered.size());
    if (!hpf_sequential::threshold(filtered.data(), filtered.size(),
                                   thresholdValue, output.data()))
    {
        output.clear();
    }
}
