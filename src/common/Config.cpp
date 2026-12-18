#include "Config.hpp"

#include <stdexcept>

using namespace std;

namespace {
bool readNumber(const char* text, int& value) {
    try {
        string input(text);
        size_t used = 0;
        value = stoi(input, &used);
        return used == input.size();
    } catch (const exception&) {
        return false;
    }
}
}

bool parseConfig(int argc, char* argv[], Config& config, string& error) {
    for (int i = 1; i < argc; ++i) {
        const string option = argv[i];
        if (i + 1 >= argc) {
            error = "Missing value for " + option;
            return false;
        }

        const string value = argv[++i];
        if (option == "--mode") config.mode = value;
        else if (option == "--input") config.inputPath = value;
        else if (option == "--output") config.outputPath = value;
        else if (option == "--threads") {
            if (!readNumber(value.c_str(), config.threads) || config.threads < 1) {
                error = "Thread count must be a whole number above 0";
                return false;
            }
        } else if (option == "--threshold") {
            if (!readNumber(value.c_str(), config.threshold) || config.threshold < 0 || config.threshold > 255) {
                error = "Threshold must be a whole number from 0 to 255";
                return false;
            }
        } else {
            error = "Unknown option: " + option;
            return false;
        }
    }

    if (config.mode != "sequential" && config.mode != "openmp" && config.mode != "mpi") {
        error = "Mode must be sequential, openmp, or mpi";
        return false;
    }
    if (config.inputPath.empty() || config.outputPath.empty()) {
        error = "Input and output paths are required";
        return false;
    }
    return true;
}

string usageText() {
    return "Usage: ParallelHPF.exe --mode sequential|openmp|mpi --input <file> --output <file> "
        "[--threads <count>] [--threshold 0-255]";
}
