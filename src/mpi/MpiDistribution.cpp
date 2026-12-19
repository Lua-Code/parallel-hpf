#include "MpiDistribution.hpp"

#include <algorithm>
#include <climits>
#include <exception>

namespace
{
constexpr int ROOT_RANK = 0;
constexpr int TAG_ROWS_MOVING_UP = 1;
constexpr int TAG_ROWS_MOVING_DOWN = 2;

bool convertToMpiInt(std::int64_t value, int& result)
{
    if (value < 0 || value > INT_MAX)
    {
        return false;
    }
    result = static_cast<int>(value);
    return true;
}

DistributionStatus prepareBuffers(int worldSize, LocalImage& localImage,
                                  int& receiveCount)
{
    const std::int64_t width = localImage.width;
    const int ownedRows = localImage.partition.ownedRows;

    try
    {
        if (!convertToMpiInt(ownedRows * width, receiveCount))
        {
            return DistributionStatus::ImageTooLarge;
        }

        if (localImage.rank == ROOT_RANK)
        {
            localImage.pixelCounts.resize(static_cast<std::size_t>(worldSize));
            localImage.pixelDisplacements.resize(static_cast<std::size_t>(worldSize));

            for (int r = 0; r < worldSize; ++r)
            {
                const RowPartition part =
                    computeRowPartition(localImage.height, worldSize, r);
                const std::size_t index = static_cast<std::size_t>(r);

                if (!convertToMpiInt(part.ownedRows * width,
                                     localImage.pixelCounts[index]) ||
                    !convertToMpiInt(part.startRow * width,
                                     localImage.pixelDisplacements[index]))
                {
                    return DistributionStatus::ImageTooLarge;
                }
            }
        }

        if (ownedRows > 0)
        {
            const std::size_t rowLength = static_cast<std::size_t>(width);
            const std::size_t localRows = static_cast<std::size_t>(ownedRows) + 2;

            if (localRows > localImage.pixels.max_size() / rowLength)
            {
                return DistributionStatus::AllocationFailed;
            }

            localImage.pixels.assign(localRows * rowLength, 0);
        }
    }
    catch (const std::exception&)
    {
        return DistributionStatus::AllocationFailed;
    }

    return DistributionStatus::Success;
}
}

RowPartition computeRowPartition(int height, int processCount, int rank)
{
    const int baseRows = height / processCount;
    const int remainder = height % processCount;

    RowPartition partition;
    partition.ownedRows = baseRows + (rank < remainder ? 1 : 0);
    partition.startRow = rank * baseRows + std::min(rank, remainder);
    partition.endRow = partition.startRow + partition.ownedRows;
    return partition;
}

DistributionStatus validateImage(int width, int height, std::size_t pixelCount)
{
    if (width <= 0 || height <= 0)
    {
        return DistributionStatus::InvalidDimensions;
    }

    const std::int64_t totalPixels = static_cast<std::int64_t>(width) * height;
    if (totalPixels > INT_MAX)
    {
        return DistributionStatus::ImageTooLarge;
    }

    if (pixelCount != static_cast<std::size_t>(totalPixels))
    {
        return DistributionStatus::BufferSizeMismatch;
    }

    return DistributionStatus::Success;
}

DistributionStatus distributeImage(const std::vector<std::uint8_t>& rootPixels,
                                   int width, int height, MPI_Comm comm,
                                   LocalImage& localImage)
{
    localImage = LocalImage{};

    int rank = 0;
    int worldSize = 0;
    MPI_Comm_rank(comm, &rank);
    MPI_Comm_size(comm, &worldSize);

    int statusCode = 0;
    if (rank == ROOT_RANK)
    {
        statusCode = static_cast<int>(
            validateImage(width, height, rootPixels.size()));
    }
    MPI_Bcast(&statusCode, 1, MPI_INT, ROOT_RANK, comm);
    if (statusCode != static_cast<int>(DistributionStatus::Success))
    {
        return static_cast<DistributionStatus>(statusCode);
    }

    int dimensions[2] = {width, height};
    MPI_Bcast(dimensions, 2, MPI_INT, ROOT_RANK, comm);

    localImage.width = dimensions[0];
    localImage.height = dimensions[1];
    localImage.rank = rank;
    localImage.activeRanks = std::min(worldSize, localImage.height);
    localImage.partition =
        computeRowPartition(localImage.height, worldSize, rank);

    int receiveCount = 0;
    const int localCode =
        static_cast<int>(prepareBuffers(worldSize, localImage, receiveCount));

    int globalCode = 0;
    MPI_Allreduce(&localCode, &globalCode, 1, MPI_INT, MPI_MAX, comm);
    if (globalCode != static_cast<int>(DistributionStatus::Success))
    {
        localImage = LocalImage{};
        return static_cast<DistributionStatus>(globalCode);
    }

    std::uint8_t unusedPixel = 0;
    std::uint8_t* receiveBuffer = &unusedPixel;
    if (localImage.partition.ownedRows > 0)
    {
        receiveBuffer = localImage.pixels.data() + localImage.width;
    }

    MPI_Scatterv(rootPixels.data(), localImage.pixelCounts.data(),
                 localImage.pixelDisplacements.data(), MPI_UNSIGNED_CHAR,
                 receiveBuffer, receiveCount, MPI_UNSIGNED_CHAR, ROOT_RANK, comm);

    return DistributionStatus::Success;
}

void exchangeHaloRows(LocalImage& localImage, MPI_Comm comm)
{
    const int ownedRows = localImage.partition.ownedRows;
    if (ownedRows == 0)
    {
        return;
    }

    const int rank = localImage.rank;
    const int upper = rank > 0 ? rank - 1 : MPI_PROC_NULL;
    const int lower =
        rank + 1 < localImage.activeRanks ? rank + 1 : MPI_PROC_NULL;

    const int width = localImage.width;
    const std::size_t rowLength = static_cast<std::size_t>(width);
    std::uint8_t* topHalo = localImage.pixels.data();
    std::uint8_t* firstOwnedRow = topHalo + rowLength;
    std::uint8_t* lastOwnedRow = topHalo + ownedRows * rowLength;
    std::uint8_t* bottomHalo = lastOwnedRow + rowLength;

    MPI_Sendrecv(firstOwnedRow, width, MPI_UNSIGNED_CHAR, upper,
                 TAG_ROWS_MOVING_UP,
                 bottomHalo, width, MPI_UNSIGNED_CHAR, lower,
                 TAG_ROWS_MOVING_UP, comm, MPI_STATUS_IGNORE);

    MPI_Sendrecv(lastOwnedRow, width, MPI_UNSIGNED_CHAR, lower,
                 TAG_ROWS_MOVING_DOWN,
                 topHalo, width, MPI_UNSIGNED_CHAR, upper,
                 TAG_ROWS_MOVING_DOWN, comm, MPI_STATUS_IGNORE);
}
