#pragma once

#include <string>

#include "image.h"
#include "selection.h"

enum class RotationResult {
    Success,
    UnsupportedAngle,
    SelectionNotSquare
};

enum class FilterResult {
    Success,
    InvalidParameter,
    GrayscaleImage
};

void cropImage(Image& image, const Selection& selection);
RotationResult rotateImage(Image& image, const Selection& selection, int angle);
void printHistogram(const Image& image, int numBins, int maxStars);
void equalizeImage(Image& image);
FilterResult applyFilter(Image& image, const Selection& selection, const std::string& filter);
