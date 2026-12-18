#pragma once

#include "Image.hpp"
#include <string>

using namespace std;

bool loadGrayscaleImage(const string& path, Image& image, string& error);
bool saveGrayscaleImage(const string& path, const Image& image, string& error);
