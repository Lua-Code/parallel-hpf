#include "OpenMPFilter.hpp"

#include <omp.h>

#include <climits>
#include <cstdlib>

namespace hpf_openmp
{
namespace
{
int resolveThreads(int numThreads)
{
    return numThreads > 0 ? numThreads : omp_get_max_threads();
}

// Kept separate from the parallel loop because MSVC optimizes it better there.
void filterRow(const std::uint8_t* pixels, int w, int h, int y, int* output)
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
}

bool highPass(const std::uint8_t* pixels, int width, int height,
              int* output, int numThreads)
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
    const int threads = resolveThreads(numThreads);

    // Rows are split among threads. The input is read-only and each thread
    // writes only its own output pixels, so there are no data races.
    // (int loop variable: MSVC supports OpenMP 2.0, which needs signed.)
    #pragma omp parallel for num_threads(threads) schedule(static)
    for (int y = 0; y < h; ++y)
    {
        filterRow(pixels, w, h, y, output);
    }
    return true;
}

bool threshold(const int* filtered, std::size_t count, int thresholdValue,
               std::uint8_t* output, int numThreads)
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

    const int n = static_cast<int>(count);
    const int threads = resolveThreads(numThreads);

    #pragma omp parallel for num_threads(threads) schedule(static)
    for (int i = 0; i < n; ++i)
    {
        output[i] = (std::abs(filtered[i]) > thresholdValue) ? 255 : 0;
    }
    return true;
}
}
