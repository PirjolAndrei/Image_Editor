#include "image_operations.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <vector>

#include "helper_functions.h"

using PixelMatrix = std::vector<std::vector<Color>>;
using Kernel = std::array<std::array<double, 3>, 3>;

bool isSupportedAngle(int angle)
{
    return angle == 90 || angle == -90 ||
           angle == 180 || angle == -180 ||
           angle == 270 || angle == -270 ||
           angle == 360 || angle == -360;
}

int normalizeAngle(int angle)
{
    int normalized = angle % 360;

    if (normalized < 0) {
        normalized += 360;
    }

    return normalized;
}

PixelMatrix rotateClockwise90(const PixelMatrix& pixels)
{
    if (pixels.empty() || pixels.front().empty()) {
        return {};
    }

    const int oldHeight = static_cast<int>(pixels.size());
    const int oldWidth = static_cast<int>(pixels.front().size());
    PixelMatrix rotated(oldWidth, std::vector<Color>(oldHeight));

    for (int row = 0; row < oldHeight; ++row) {
        for (int col = 0; col < oldWidth; ++col) {
            rotated[col][oldHeight - row - 1] = pixels[row][col];
        }
    }

    return rotated;
}

PixelMatrix copySelection(const Image& image, const Selection& selection)
{
    const int selectedHeight = selection.p2.y - selection.p1.y;
    const int selectedWidth = selection.p2.x - selection.p1.x;
    PixelMatrix selected(selectedHeight, std::vector<Color>(selectedWidth));

    for (int row = 0; row < selectedHeight; ++row) {
        for (int col = 0; col < selectedWidth; ++col) {
            selected[row][col] = image.pixels[selection.p1.y + row][selection.p1.x + col];
        }
    }

    return selected;
}

void applyKernel(Image& image, const Selection& selection, const Kernel& kernel, double divisor)
{
    PixelMatrix result = image.pixels;

    for (int row = selection.p1.y; row < selection.p2.y; ++row) {
        for (int col = selection.p1.x; col < selection.p2.x; ++col) {
            if (row == 0 || col == 0 || row == image.height - 1 || col == image.width - 1) {
                continue;
            }

            double sums[3] = {0.0, 0.0, 0.0};

            for (int kernelRow = 0; kernelRow < 3; ++kernelRow) {
                for (int kernelCol = 0; kernelCol < 3; ++kernelCol) {
                    const Color& neighbor = image.pixels[row + kernelRow - 1][col + kernelCol - 1];
                    sums[0] += kernel[kernelRow][kernelCol] * neighbor.r;
                    sums[1] += kernel[kernelRow][kernelCol] * neighbor.g;
                    sums[2] += kernel[kernelRow][kernelCol] * neighbor.b;
                }
            }

            result[row][col].r = clampValue(static_cast<int>(std::round(sums[0] / divisor)), 0, image.max_value);
            result[row][col].g = clampValue(static_cast<int>(std::round(sums[1] / divisor)), 0, image.max_value);
            result[row][col].b = clampValue(static_cast<int>(std::round(sums[2] / divisor)), 0, image.max_value);
        }
    }

    image.pixels = std::move(result);
}

bool isPowerOfTwoBinCount(int value)
{
    return value >= 2 && value <= 256 && (value & (value - 1)) == 0;
}

void cropImage(Image& image, const Selection& selection)
{
    const int newWidth = selection.p2.x - selection.p1.x;
    const int newHeight = selection.p2.y - selection.p1.y;
    PixelMatrix cropped(newHeight, std::vector<Color>(newWidth));

    for (int row = 0; row < newHeight; ++row) {
        for (int col = 0; col < newWidth; ++col) {
            cropped[row][col] = image.pixels[selection.p1.y + row][selection.p1.x + col];
        }
    }

    image.pixels = std::move(cropped);
    image.width = newWidth;
    image.height = newHeight;
}

RotationResult rotateImage(Image& image, const Selection& selection, int angle)
{
    if (!isSupportedAngle(angle)) {
        return RotationResult::UnsupportedAngle;
    }

    const bool fullImageSelected = selection.p1.x == 0 && selection.p1.y == 0 &&
                                   selection.p2.x == image.width && selection.p2.y == image.height;
    const int selectedWidth = selection.p2.x - selection.p1.x;
    const int selectedHeight = selection.p2.y - selection.p1.y;

    if (!fullImageSelected && selectedWidth != selectedHeight) {
        return RotationResult::SelectionNotSquare;
    }

    PixelMatrix rotated = copySelection(image, selection);
    const int rotationCount = normalizeAngle(angle) / 90;
    for (int rotation = 0; rotation < rotationCount; ++rotation) {
        rotated = rotateClockwise90(rotated);
    }

    if (fullImageSelected) {
        image.pixels = std::move(rotated);
        image.height = static_cast<int>(image.pixels.size());
        image.width = image.pixels.empty() ? 0 : static_cast<int>(image.pixels.front().size());
    } else {
        for (int row = 0; row < selectedHeight; ++row) {
            for (int col = 0; col < selectedWidth; ++col) {
                image.pixels[selection.p1.y + row][selection.p1.x + col] = rotated[row][col];
            }
        }
    }

    return RotationResult::Success;
}

void printHistogram(const Image& image, int numBins, int maxStars)
{
    if (image.is_color) {
        std::cout << "Black and white image needed\n";
        return;
    }

    if (!isPowerOfTwoBinCount(numBins) || maxStars < 0) {
        std::cout << "Invalid command\n";
        return;
    }

    std::vector<int> bins(numBins, 0);
    const int binSize = std::max(1, static_cast<int> (ceil(static_cast<double>(image.max_value) / numBins)));

    for (const auto& row : image.pixels) {
        for (const Color& pixel : row) {
            int binIndex = pixel.r / binSize;
            if (binIndex >= numBins) {
                binIndex = numBins - 1;
            }
            ++bins[binIndex];
        }
    }

    const int maxFrequency = *std::max_element(bins.begin(), bins.end());
    for (int frequency : bins) {
        const int numStars = maxFrequency == 0
                                 ? 0
                                 : static_cast<int>((static_cast<double>(frequency) / maxFrequency) * maxStars);

        std::cout << numStars << "\t|\t";

        for (int star = 0; star < numStars; ++star) {
            std::cout << '*';
        }

        std::cout << '\n';
    }
}

void equalizeImage(Image& image)
{
    std::array<double, 256> histogram{};
    std::array<double, 256> cumulativeHistogram{};
    const int totalPixels = image.width * image.height;
    const double area = static_cast<double>(totalPixels);

    for (const auto& row : image.pixels) {
        for (const Color& pixel : row) {
            ++histogram[pixel.r];
        }
    }

    cumulativeHistogram[0] = histogram[0];
    for (int value = 1; value < 256; ++value) {
        cumulativeHistogram[value] = cumulativeHistogram[value - 1] + histogram[value];
    }

    for (auto& row : image.pixels) {
        for (Color& pixel : row) {
            const double mappedValue = (cumulativeHistogram[pixel.r] * 255.0) / area;
            const int newValue = clampValue(static_cast<int>(std::round(mappedValue)), 0, 255);
            pixel.r = newValue;
            pixel.g = newValue;
            pixel.b = newValue;
        }
    }
}

FilterResult applyFilter(Image& image, const Selection& selection, const std::string& filter)
{
    if (!image.is_color) {
        return FilterResult::GrayscaleImage;
    }

    static const Kernel edge = {{
        {{-1.0, -1.0, -1.0}},
        {{-1.0,  8.0, -1.0}},
        {{-1.0, -1.0, -1.0}}
    }};

    static const Kernel sharpen = {{
        {{ 0.0, -1.0,  0.0}},
        {{-1.0,  5.0, -1.0}},
        {{ 0.0, -1.0,  0.0}}
    }};

    static const Kernel blur = {{
        {{1.0, 1.0, 1.0}},
        {{1.0, 1.0, 1.0}},
        {{1.0, 1.0, 1.0}}
    }};

    static const Kernel gaussianBlur = {{
        {{1.0, 2.0, 1.0}},
        {{2.0, 4.0, 2.0}},
        {{1.0, 2.0, 1.0}}
    }};

    if (filter == "EDGE") {
        applyKernel(image, selection, edge, 1.0);
    } else if (filter == "SHARPEN") {
        applyKernel(image, selection, sharpen, 1.0);
    } else if (filter == "BLUR") {
        applyKernel(image, selection, blur, 9.0);
    } else if (filter == "GAUSSIAN_BLUR") {
        applyKernel(image, selection, gaussianBlur, 16.0);
    } else {
        return FilterResult::InvalidParameter;
    }

    return FilterResult::Success;
}
