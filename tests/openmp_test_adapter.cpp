#include "OpenMPFilter.hpp"

extern "C"
{
    __declspec(dllexport)
    int test_hpf(
        const std::uint8_t* pixels,
        int width,
        int height,
        int* output,
        int threads)
    {
        return hpf_openmp::highPass(
            pixels, width, height, output, threads
        ) ? 1 : 0;
    }

    __declspec(dllexport)
    int test_threshold(
        const int* filtered,
        std::size_t count,
        int threshold,
        std::uint8_t* output,
        int threads)
    {
        return hpf_openmp::threshold(
            filtered, count, threshold, output, threads
        ) ? 1 : 0;
    }
}