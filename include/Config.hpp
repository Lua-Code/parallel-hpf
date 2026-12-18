#pragma once

#include <string>

using namespace std;

struct Config {
    string mode;
    string inputPath;
    string outputPath;
    int threads = 1;
    int threshold = 100;
};

bool parseConfig(int argc, char* argv[], Config& config, string& error);
string usageText();
