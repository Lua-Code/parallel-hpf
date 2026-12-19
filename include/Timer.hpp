#pragma once

#include <chrono>

// Measures elapsed wall-clock time from construction.
class Timer
{
public:
    double elapsedMs() const
    {
        return std::chrono::duration<double, std::milli>(Clock::now() - start_)
            .count();
    }

private:
    using Clock = std::chrono::steady_clock;
    Clock::time_point start_ = Clock::now();
};
