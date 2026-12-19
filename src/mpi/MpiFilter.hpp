#pragma once

#include "MpiDistribution.hpp"

struct MpiFilterTimings
{
    double distribution = 0.0;
    double haloExchange = 0.0;
    double computation = 0.0;
    double threshold = 0.0;
    double gathering = 0.0;
    double total = 0.0;
};

// Filters and thresholds the image across all ranks of comm. Every rank must
// call it. Only the root's image, size, threshold and rootFiltered are used,
// and only the root receives results. timings are the slowest rank's, in seconds.
//
// rootFiltered is optional. When the root passes it, the signed HPF values are
// gathered too. That extra gather is not included in timings.
DistributionStatus applyMpiFilterAndThreshold(
    const std::vector<std::uint8_t>& rootPixels, int width, int height,
    int thresholdValue, MPI_Comm comm, std::vector<std::uint8_t>& rootEdges,
    MpiFilterTimings& timings, std::vector<int>* rootFiltered = nullptr);
