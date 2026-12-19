
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace hpf_openmp
{

bool highPass(const std::uint8_t* pixels, int width, int height,
              int* output, int numThreads = 0);

// output must have room for count bytes. thresholdValue must be in 0..255.
bool threshold(const int* filtered, std::size_t count, int thresholdValue,
               std::uint8_t* output, int numThreads = 0);
}

template <class ImageT>
inline void applyOpenMPHPF(const ImageT& input, std::vector<int>& output,
                           int numThreads = 0)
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
    if (!hpf_openmp::highPass(input.pixels.data(), w, h, output.data(),
                              numThreads))
    {
        output.clear();
    }
}

inline void applyOpenMPThreshold(const std::vector<int>& filtered,
                                 std::vector<std::uint8_t>& output,
                                 int thresholdValue, int numThreads = 0)
{
    output.resize(filtered.size());
    if (!hpf_openmp::threshold(filtered.data(), filtered.size(),
                               thresholdValue, output.data(), numThreads))
    {
        output.clear();
    }
}
