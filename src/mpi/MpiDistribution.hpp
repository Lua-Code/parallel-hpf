#pragma once

#include <mpi.h>

#include <cstddef>
#include <cstdint>
#include <vector>

enum class DistributionStatus : int
{
    Success = 0,
    InvalidDimensions = 1,
    ImageTooLarge = 2,
    BufferSizeMismatch = 3,
    AllocationFailed = 4,
    InvalidThreshold = 5
};

struct RowPartition
{
    int ownedRows = 0;
    int startRow = 0;
    int endRow = 0;
};

struct LocalImage
{
    int width = 0;
    int height = 0;
    int rank = 0;
    int activeRanks = 0;
    RowPartition partition;
    std::vector<std::uint8_t> pixels;
    std::vector<int> pixelCounts;
    std::vector<int> pixelDisplacements;
};

RowPartition computeRowPartition(int height, int processCount, int rank);

DistributionStatus validateImage(int width, int height, std::size_t pixelCount);

DistributionStatus distributeImage(const std::vector<std::uint8_t>& rootPixels,
                                   int width, int height, MPI_Comm comm,
                                   LocalImage& localImage);

void exchangeHaloRows(LocalImage& localImage, MPI_Comm comm);
