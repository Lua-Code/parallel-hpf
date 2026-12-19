#pragma once

#include "Image.hpp"
#include <string>

bool loadGrayscaleImage(const std::string& path, Image& image, std::string& error);
bool saveGrayscaleImage(const std::string& path, const Image& image, std::string& error);
