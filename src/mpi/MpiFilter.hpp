#pragma once

#include "MpiDistribution.hpp"

struct MpiFilterTimings
{
    double distribution = 0.0;
    double haloExchange = 0.0;
    double computation = 0.0;
    double gathering = 0.0;
    double total = 0.0;
};

DistributionStatus applyMpiHighPassFilter(
    const std::vector<std::uint8_t>& rootPixels, int width, int height,
    MPI_Comm comm, std::vector<int>& rootResult, MpiFilterTimings& timings);
