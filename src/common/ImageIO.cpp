#include "ImageIO.hpp"

#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>

using namespace std;

bool loadGrayscaleImage(const string& path, Image& image, string& error) {
    const cv::Mat loaded = cv::imread(path, cv::IMREAD_GRAYSCALE);
    if (loaded.empty()) {
        error = "Could not open input image: " + path;
        return false;
    }

    image.width = loaded.cols;
    image.height = loaded.rows;
    image.pixels.resize(static_cast<size_t>(image.width) * image.height);
    for (int y = 0; y < image.height; ++y) {
        copy_n(loaded.ptr<uint8_t>(y), image.width,
               image.pixels.begin() + static_cast<size_t>(y) * image.width);
    }
    return true;
}

bool saveGrayscaleImage(const string& path, const Image& image, string& error) {
    if (image.width <= 0 || image.height <= 0 ||
        image.pixels.size() != static_cast<size_t>(image.width) * image.height) {
        error = "Image data has invalid dimensions";
        return false;
    }

    cv::Mat output(image.height, image.width, CV_8UC1);

    for (int y = 0; y < image.height; y++) {
        for (int x = 0; x < image.width; x++) {
            output.at<uchar>(y, x) = image.pixels[y * image.width + x];
        }
    }

    bool saved = false;
    try {
        saved = cv::imwrite(path, output);
    } catch (const cv::Exception&) {
        saved = false;
    }

    if (saved == false) {
        error = "Could not save output image: " + path;
        return false;
    }

    return true;
}