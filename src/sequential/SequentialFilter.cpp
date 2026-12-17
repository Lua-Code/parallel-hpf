#include "SequentialFilter.hpp"

#include <climits>
#include <cstdlib>

namespace hpf_sequential
{

bool highPass(const std::uint8_t* pixels, int width, int height,
              int* output)
{
    if (pixels == nullptr || output == nullptr || width <= 0 || height <= 0)
    {
        return false;
    }
    if (static_cast<long long>(width) * height > INT_MAX)
    {
        return false;
    }

    const int w = width;
    const int h = height;

    for (int y = 0; y < h; ++y)
    {
        for (int x = 0; x < w; ++x)
        {
            const std::size_t idx = static_cast<std::size_t>(y) * w + x;
            int sum = 4 * static_cast<int>(pixels[idx]);

            // Outside the image counts as 0 (zero padding): skip the term.
            if (y > 0)     sum -= pixels[idx - w];
            if (y < h - 1) sum -= pixels[idx + w];
            if (x > 0)     sum -= pixels[idx - 1];
            if (x < w - 1) sum -= pixels[idx + 1];

            output[idx] = sum;
        }
    }
    return true;
}

bool threshold(const int* filtered, std::size_t count, int thresholdValue,
               std::uint8_t* output)
{
    if (thresholdValue < 0 || thresholdValue > 255)
    {
        return false;
    }
    if (count > 0 && (filtered == nullptr || output == nullptr))
    {
        return false;
    }
    if (count > static_cast<std::size_t>(INT_MAX))
    {
        return false;
    }

    for (std::size_t i = 0; i < count; ++i)
    {
        output[i] = (std::abs(filtered[i]) > thresholdValue) ? 255 : 0;
    }
    return true;
}
}
