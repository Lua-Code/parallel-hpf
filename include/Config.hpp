#pragma once

#include <string>

struct Config {
    std::string mode;
    std::string inputPath;
    std::string outputPath;
    std::string hpfOutputPath;  // optional: raw signed HPF buffer
    std::string hpfImagePath;   // optional: viewable HPF image
    int threads = 0;            // 0 = use all available threads
    int threshold = 100;
};

bool parseConfig(int argc, char* argv[], Config& config, std::string& error);
std::string usageText();
