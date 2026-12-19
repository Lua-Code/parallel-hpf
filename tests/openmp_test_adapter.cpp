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
#include <chrono>

extern "C" __declspec(dllexport)
int test_timed(
    const std::uint8_t* pixels,
    int width,
    int height,
    int* filtered,
    std::uint8_t* edges,
    int threshold,
    int threads,
    double* times)
{
    using Clock = std::chrono::steady_clock;

    auto start = Clock::now();

    if (!hpf_openmp::highPass(
        pixels, width, height, filtered, threads))
    {
        return 0;
    }

    auto middle = Clock::now();

    std::size_t count =
        static_cast<std::size_t>(width) * height;

    if (!hpf_openmp::threshold(
        filtered, count, threshold, edges, threads))
    {
        return 0;
    }

    auto end = Clock::now();

    times[0] = std::chrono::duration<double, std::milli>(
        middle - start
    ).count();

    times[1] = std::chrono::duration<double, std::milli>(
        end - middle
    ).count();

    times[2] = std::chrono::duration<double, std::milli>(
        end - start
    ).count();

    return 1;
}