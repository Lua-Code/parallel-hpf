#include "MpiFilter.hpp"

#include <cstddef>
#include <cstdlib>
#include <exception>

namespace
{
constexpr int ROOT_RANK = 0;

DistributionStatus allocateResults(const LocalImage& localImage,
                                   std::vector<int>& localResult,
                                   std::vector<std::uint8_t>& localEdges,
                                   std::vector<std::uint8_t>& rootEdges,
                                   std::vector<int>* rootFiltered)
{
    const std::size_t width = static_cast<std::size_t>(localImage.width);

    try
    {
        localResult.resize(localImage.partition.ownedRows * width);
        localEdges.resize(localResult.size());
        if (localImage.rank == ROOT_RANK)
        {
            rootEdges.resize(localImage.height * width);
            if (rootFiltered != nullptr)
            {
                rootFiltered->resize(localImage.height * width);
            }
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

void computeThreshold(const std::vector<int>& localResult, int thresholdValue,
                      std::vector<std::uint8_t>& localEdges)
{
    for (std::size_t i = 0; i < localResult.size(); ++i)
    {
        localEdges[i] = (std::abs(localResult[i]) > thresholdValue) ? 255 : 0;
    }
}

// Collects each rank's rows on the root, in image order.
template <class T>
void gatherRows(const std::vector<T>& localRows, T* rootRows, MPI_Datatype type,
                const LocalImage& localImage, MPI_Comm comm)
{
    const T unusedValue = 0;
    const T* sendBuffer = localRows.empty() ? &unusedValue : localRows.data();
    MPI_Gatherv(sendBuffer, static_cast<int>(localRows.size()), type,
                rootRows, localImage.pixelCounts.data(),
                localImage.pixelDisplacements.data(), type, ROOT_RANK, comm);
}
}

DistributionStatus applyMpiFilterAndThreshold(
    const std::vector<std::uint8_t>& rootPixels, int width, int height,
    int thresholdValue, MPI_Comm comm, std::vector<std::uint8_t>& rootEdges,
    MpiFilterTimings& timings, std::vector<int>* rootFiltered)
{
    rootEdges.clear();
    if (rootFiltered != nullptr)
    {
        rootFiltered->clear();
    }
    timings = MpiFilterTimings{};

    // The root decides both settings, so all ranks make the same MPI calls.
    int settings[2] = {thresholdValue, rootFiltered != nullptr ? 1 : 0};
    MPI_Bcast(settings, 2, MPI_INT, ROOT_RANK, comm);
    const int sharedThreshold = settings[0];
    const bool gatherFiltered = settings[1] != 0;
    if (sharedThreshold < 0 || sharedThreshold > 255)
    {
        return DistributionStatus::InvalidThreshold;
    }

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
    std::vector<std::uint8_t> localEdges;
    const int localCode = static_cast<int>(allocateResults(
        localImage, localResult, localEdges, rootEdges, rootFiltered));
    int globalCode = 0;
    MPI_Allreduce(&localCode, &globalCode, 1, MPI_INT, MPI_MAX, comm);
    if (globalCode != static_cast<int>(DistributionStatus::Success))
    {
        rootEdges.clear();
        if (rootFiltered != nullptr)
        {
            rootFiltered->clear();
        }
        return static_cast<DistributionStatus>(globalCode);
    }

    const double computeStartTime = MPI_Wtime();
    computeHighPass(localImage, localResult);
    const double computedTime = MPI_Wtime();

    computeThreshold(localResult, sharedThreshold, localEdges);
    const double thresholdedTime = MPI_Wtime();

    gatherRows(localEdges, rootEdges.data(), MPI_UNSIGNED_CHAR, localImage, comm);
    const double endTime = MPI_Wtime();

    if (gatherFiltered)
    {
        gatherRows(localResult,
                   rootFiltered != nullptr ? rootFiltered->data() : nullptr,
                   MPI_INT, localImage, comm);
    }

    const double localTimes[6] = {
        distributedTime - startTime, exchangedTime - distributedTime,
        computedTime - computeStartTime, thresholdedTime - computedTime,
        endTime - thresholdedTime, endTime - startTime};
    double slowestTimes[6] = {};
    MPI_Reduce(localTimes, slowestTimes, 6, MPI_DOUBLE, MPI_MAX, ROOT_RANK, comm);

    timings.distribution = slowestTimes[0];
    timings.haloExchange = slowestTimes[1];
    timings.computation = slowestTimes[2];
    timings.threshold = slowestTimes[3];
    timings.gathering = slowestTimes[4];
    timings.total = slowestTimes[5];
    return DistributionStatus::Success;
}
