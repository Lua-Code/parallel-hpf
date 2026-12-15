#include "MpiFilter.hpp"

#include <exception>

namespace
{
constexpr int ROOT_RANK = 0;

DistributionStatus allocateResults(const LocalImage& localImage,
                                   std::vector<int>& localResult,
                                   std::vector<int>& rootResult)
{
    const std::size_t width = static_cast<std::size_t>(localImage.width);

    try
    {
        localResult.resize(localImage.partition.ownedRows * width);
        if (localImage.rank == ROOT_RANK)
        {
            rootResult.resize(localImage.height * width);
        }
    }
    catch (const std::exception&)
    {
        return DistributionStatus::AllocationFailed;
    }

    return DistributionStatus::Success;
}

void computeHighPass(const LocalImage& localImage, std::vector<int>& localResult)
{
    const int width = localImage.width;
    const std::size_t rowLength = static_cast<std::size_t>(width);

    for (int row = 0; row < localImage.partition.ownedRows; ++row)
    {
        const std::uint8_t* above = localImage.pixels.data() + row * rowLength;
        const std::uint8_t* current = above + rowLength;
        const std::uint8_t* below = current + rowLength;
        int* output = localResult.data() + row * rowLength;

        for (int column = 0; column < width; ++column)
        {
            const int left = column > 0 ? current[column - 1] : 0;
            const int right = column < width - 1 ? current[column + 1] : 0;

            output[column] = 4 * current[column] - left - right
                             - above[column] - below[column];
        }
    }
}
}

DistributionStatus applyMpiHighPassFilter(
    const std::vector<std::uint8_t>& rootPixels, int width, int height,
    MPI_Comm comm, std::vector<int>& rootResult, MpiFilterTimings& timings)
{
    rootResult.clear();
    timings = MpiFilterTimings{};

    MPI_Barrier(comm);
    const double startTime = MPI_Wtime();

    LocalImage localImage;
    const DistributionStatus distributionStatus =
        distributeImage(rootPixels, width, height, comm, localImage);
    if (distributionStatus != DistributionStatus::Success)
    {
        return distributionStatus;
    }
    const double distributedTime = MPI_Wtime();

    exchangeHaloRows(localImage, comm);
    const double exchangedTime = MPI_Wtime();

    std::vector<int> localResult;
    const int localCode =
        static_cast<int>(allocateResults(localImage, localResult, rootResult));
    int globalCode = 0;
    MPI_Allreduce(&localCode, &globalCode, 1, MPI_INT, MPI_MAX, comm);
    if (globalCode != static_cast<int>(DistributionStatus::Success))
    {
        rootResult.clear();
        return static_cast<DistributionStatus>(globalCode);
    }

    const double computeStartTime = MPI_Wtime();
    computeHighPass(localImage, localResult);
    const double computedTime = MPI_Wtime();

    int unusedValue = 0;
    const int* sendBuffer =
        localResult.empty() ? &unusedValue : localResult.data();
    MPI_Gatherv(sendBuffer, static_cast<int>(localResult.size()), MPI_INT,
                rootResult.data(), localImage.pixelCounts.data(),
                localImage.pixelDisplacements.data(), MPI_INT, ROOT_RANK, comm);
    const double endTime = MPI_Wtime();

    const double localTimes[5] = {
        distributedTime - startTime, exchangedTime - distributedTime,
        computedTime - computeStartTime, endTime - computedTime,
        endTime - startTime};
    double slowestTimes[5] = {};
    MPI_Reduce(localTimes, slowestTimes, 5, MPI_DOUBLE, MPI_MAX, ROOT_RANK, comm);

    timings.distribution = slowestTimes[0];
    timings.haloExchange = slowestTimes[1];
    timings.computation = slowestTimes[2];
    timings.gathering = slowestTimes[3];
    timings.total = slowestTimes[4];
    return DistributionStatus::Success;
}
