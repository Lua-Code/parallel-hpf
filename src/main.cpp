#include "Config.hpp"
#include "Image.hpp"
#include "ImageIO.hpp"
#include "Timer.hpp"
#include "mpi/MpiFilter.hpp"
#include "openmp/OpenMPFilter.hpp"
#include "sequential/SequentialFilter.hpp"

#include <mpi.h>

#include <algorithm>
#include <cstdint>
#include <exception>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr int ROOT_RANK = 0;

struct Result
{
    std::vector<int> filtered;
    std::vector<std::uint8_t> edges;
};

bool needsFilteredOutput(const Config& config)
{
    return !config.hpfOutputPath.empty() || !config.hpfImagePath.empty();
}

bool saveRawFiltered(const std::string& path, const std::vector<int>& filtered,
                     std::string& error)
{
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(filtered.data()),
               static_cast<std::streamsize>(filtered.size() * sizeof(int)));
    file.close();
    if (!file)
    {
        error = "Could not save HPF output: " + path;
        return false;
    }
    return true;
}

// For viewing only: mid-grey is 0, brighter is positive, darker is negative.
Image makeFilteredPreview(const Image& input, const std::vector<int>& filtered)
{
    Image preview;
    preview.width = input.width;
    preview.height = input.height;
    preview.pixels.resize(filtered.size());
    std::transform(filtered.begin(), filtered.end(), preview.pixels.begin(),
                   [](int value) {
                       return static_cast<std::uint8_t>(
                           std::min(255, std::max(0, value + 128)));
                   });
    return preview;
}

bool saveResult(const Config& config, const Image& input, Result& result,
                std::string& error)
{
    Image edges;
    edges.width = input.width;
    edges.height = input.height;
    edges.pixels = std::move(result.edges);

    if (!saveGrayscaleImage(config.outputPath, edges, error))
    {
        return false;
    }
    if (!config.hpfOutputPath.empty() &&
        !saveRawFiltered(config.hpfOutputPath, result.filtered, error))
    {
        return false;
    }
    return config.hpfImagePath.empty() ||
           saveGrayscaleImage(config.hpfImagePath,
                              makeFilteredPreview(input, result.filtered), error);
}

// benchmarks/run_benchmarks.py reads this line, so keep its format.
void printTiming(double hpfMs, double thresholdMs, double totalMs)
{
    std::cout << "TIMING hpf_ms=" << hpfMs << " threshold_ms=" << thresholdMs
              << " total_ms=" << totalMs << std::endl;
}

bool runLocal(const Config& config, std::string& error)
{
    Image input;
    if (!loadGrayscaleImage(config.inputPath, input, error))
    {
        return false;
    }

    // Allocated before timing, as in the MPI version.
    Result result;
    result.filtered.resize(input.pixels.size());
    result.edges.resize(input.pixels.size());

    const Timer timer;
    if (config.mode == "openmp")
    {
        applyOpenMPHPF(input, result.filtered, config.threads);
    }
    else
    {
        applySequentialHPF(input, result.filtered);
    }
    const double hpfMs = timer.elapsedMs();

    if (config.mode == "openmp")
    {
        applyOpenMPThreshold(result.filtered, result.edges, config.threshold,
                             config.threads);
    }
    else
    {
        applySequentialThreshold(result.filtered, result.edges, config.threshold);
    }
    const double totalMs = timer.elapsedMs();

    if (result.edges.size() != input.pixels.size())
    {
        error = "Could not process the image";
        return false;
    }

    printTiming(hpfMs, totalMs - hpfMs, totalMs);
    return saveResult(config, input, result, error);
}

// Runs on every rank. Only the root reads, writes and reports.
bool runMpi(const Config& config, std::string& error)
{
    int rank = 0;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    const bool isRoot = rank == ROOT_RANK;

    Image input;
    int ok = 1;
    if (isRoot)
    {
        ok = loadGrayscaleImage(config.inputPath, input, error) ? 1 : 0;
    }
    MPI_Bcast(&ok, 1, MPI_INT, ROOT_RANK, MPI_COMM_WORLD);
    if (ok == 0)
    {
        return false;
    }

    Result result;
    MpiFilterTimings timings;
    const DistributionStatus status = applyMpiFilterAndThreshold(
        input.pixels, input.width, input.height, config.threshold,
        MPI_COMM_WORLD, result.edges, timings,
        needsFilteredOutput(config) ? &result.filtered : nullptr);
    if (status != DistributionStatus::Success)
    {
        error = "MPI processing failed (status " +
                std::to_string(static_cast<int>(status)) + ")";
        return false;
    }

    if (isRoot)
    {
        printTiming(timings.computation * 1000.0, timings.threshold * 1000.0,
                    timings.total * 1000.0);
        std::cout << "MPI scatter_ms=" << timings.distribution * 1000.0
                  << " halo_ms=" << timings.haloExchange * 1000.0
                  << " gather_ms=" << timings.gathering * 1000.0 << std::endl;
        ok = saveResult(config, input, result, error) ? 1 : 0;
    }
    MPI_Bcast(&ok, 1, MPI_INT, ROOT_RANK, MPI_COMM_WORLD);
    return ok != 0;
}

int mpiMain(int argc, char* argv[], const Config& config)
{
    MPI_Init(&argc, &argv);
    int rank = 0;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    std::string error;
    bool succeeded = false;
    try
    {
        succeeded = runMpi(config, error);
    }
    catch (const std::exception& exception)
    {
        // The other ranks may be waiting for this one, so stop them all.
        std::cerr << "Error: " << exception.what() << std::endl;
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    if (!succeeded && rank == ROOT_RANK)
    {
        std::cerr << "Error: " << error << std::endl;
    }
    MPI_Finalize();
    return succeeded ? 0 : 1;
}
}

int main(int argc, char* argv[])
{
    if (argc == 2 && std::string(argv[1]) == "--help")
    {
        std::cout << usageText() << std::endl;
        return 0;
    }

    Config config;
    std::string error;
    if (!parseConfig(argc, argv, config, error))
    {
        std::cerr << "Error: " << error << "\n" << usageText() << std::endl;
        return 1;
    }

    // MPI starts only in MPI mode, so the other modes run without mpiexec.
    if (config.mode == "mpi")
    {
        return mpiMain(argc, argv, config);
    }

    try
    {
        if (runLocal(config, error))
        {
            return 0;
        }
    }
    catch (const std::exception& exception)
    {
        error = exception.what();
    }
    std::cerr << "Error: " << error << std::endl;
    return 1;
}
