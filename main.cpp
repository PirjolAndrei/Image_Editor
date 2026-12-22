#include <iostream>
#include <sstream>
#include <string>

#include "image.h"
#include "image_operations.h"
#include "selection.h"

bool readInteger(std::istringstream& input, int& value)
{
    std::string token;
    if (!(input >> token)) {
        return false;
    }

    try {
        std::size_t parsedLength = 0;
        const int parsedValue = std::stoi(token, &parsedLength);

        if (parsedLength != token.size()) {
            return false;
        }
        value = parsedValue;
        return true;
    } catch (...) {
        return false;
    }
}

bool hasExtraToken(std::istringstream& input)
{
    std::string extra;
    return static_cast<bool>(input >> extra);
}

bool isValidSelection(const Image& image, const Point& p1, const Point& p2)
{
    return p1.x >= 0 && p1.y >= 0 &&
           p2.x <= image.width && p2.y <= image.height &&
           p1.x < p2.x && p1.y < p2.y;
}

void selectArea(const Image& image, Selection& selection, Point p1, Point p2, bool selectAll)
{
    if (p1.x > p2.x) {
        std::swap(p1.x, p2.x);
    }

    if (p1.y > p2.y) {
        std::swap(p1.y, p2.y);
    }

    if (!isValidSelection(image, p1, p2)) {
        std::cout << "Invalid set of coordinates\n";
        return;
    }

    selection = {p1, p2};

    if (selectAll) {
        std::cout << "Selected ALL\n";
    } else {
        std::cout << "Selected " << p1.x << ' ' << p1.y << ' ' << p2.x << ' ' << p2.y << '\n';
    }
}

void handleCommand(const std::string& line, Image& image, Selection& selection, bool& shouldExit)
{
    std::istringstream input(line);
    std::string command;

    if (!(input >> command)) {
        std::cout << "Invalid command\n";
        return;
    }

    if (command == "LOAD") {
        std::string filename;
        if (!(input >> filename) || hasExtraToken(input)) {
            std::cout << "Invalid command\n";
            return;
        }

        if (loadImage(filename, image)) {
            selection = {{0, 0}, {image.width, image.height}};
            std::cout << "Loaded " << filename << '\n';
        } else {
            selection = {{-1, -1}, {-1, -1}};
            std::cout << "Failed to load " << filename << '\n';
        }

        return;
    }

    if (command == "SELECT") {
        if (image.empty()) {
            std::cout << "No image loaded\n";
            return;
        }

        std::string firstArgument;
        if (!(input >> firstArgument)) {
            std::cout << "Invalid command\n";
            return;
        }

        if (firstArgument == "ALL") {
            if (hasExtraToken(input)) {
                std::cout << "Invalid command\n";
                return;
            }
            selectArea(image, selection, {0, 0}, {image.width, image.height}, true);
            return;
        }

        int x1 = 0;
        int y1 = 0;
        int x2 = 0;
        int y2 = 0;

        try {
            std::size_t parsedLength = 0;
            x1 = std::stoi(firstArgument, &parsedLength);
            if (parsedLength != firstArgument.size() ||
                !readInteger(input, y1) || !readInteger(input, x2) || !readInteger(input, y2) ||
                hasExtraToken(input)) {
                std::cout << "Invalid command\n";
                return;
            }
        } catch (...) {
            std::cout << "Invalid command\n";
            return;
        }

        selectArea(image, selection, {x1, y1}, {x2, y2}, false);
        return;
    }

    if (command == "HISTOGRAM") {
        if (image.empty()) {
            std::cout << "No image loaded\n";
            return;
        }

        int maxStars = 0;
        int numBins = 0;
        if (!readInteger(input, maxStars) || !readInteger(input, numBins) || hasExtraToken(input)) {
            std::cout << "Invalid command\n";
            return;
        }

        printHistogram(image, numBins, maxStars);

        return;
    }

    if (command == "EQUALIZE") {
        if (hasExtraToken(input)) {
            std::cout << "Invalid command\n";
            return;
        }

        if (image.empty()) {
            std::cout << "No image loaded\n";
            return;
        }

        if (image.is_color) {
            std::cout << "Black and white image needed\n";
            return;
        }

        equalizeImage(image);
        std::cout << "Equalize done\n";
        return;
    }

    if (command == "ROTATE") {
        if (image.empty()) {
            std::cout << "No image loaded\n";
            return;
        }

        int angle = 0;
        if (!readInteger(input, angle) || hasExtraToken(input)) {
            std::cout << "Invalid command\n";
            return;
        }

        const bool wasFullImage = selection.p1.x == 0 && selection.p1.y == 0 &&
                                  selection.p2.x == image.width && selection.p2.y == image.height;
        const RotationResult result = rotateImage(image, selection, angle);

        if (result == RotationResult::UnsupportedAngle) {
            std::cout << "Unsupported rotation angle\n";
        } else if (result == RotationResult::SelectionNotSquare) {
            std::cout << "The selection must be square\n";
        } else {
            if (wasFullImage) {
                selection = {{0, 0}, {image.width, image.height}};
            }

            std::cout << "Rotated " << angle << '\n';
        }

        return;
    }

    if (command == "CROP") {
        if (hasExtraToken(input)) {
            std::cout << "Invalid command\n";
            return;
        }

        if (image.empty()) {
            std::cout << "No image loaded\n";
            return;
        }

        cropImage(image, selection);
        selection = {{0, 0}, {image.width, image.height}};
        std::cout << "Image cropped\n";

        return;
    }

    if (command == "APPLY") {
        if (image.empty()) {
            std::cout << "No image loaded\n";
            return;
        }

        std::string filter;
        if (!(input >> filter) || hasExtraToken(input)) {
            std::cout << "Invalid command\n";
            return;
        }

        const FilterResult result = applyFilter(image, selection, filter);
        if (result == FilterResult::GrayscaleImage) {
            std::cout << "Easy, Charlie Chaplin\n";
        } else if (result == FilterResult::InvalidParameter) {
            std::cout << "APPLY parameter invalid\n";
        } else {
            std::cout << "APPLY " << filter << " done\n";
        }

        return;
    }

    if (command == "SAVE") {
        if (image.empty()) {
            std::cout << "No image loaded\n";
            return;
        }

        std::string filename;
        std::string formatOption;
        if (!(input >> filename)) {
            std::cout << "Invalid command\n";
            return;
        }

        const bool hasFormatOption = static_cast<bool>(input >> formatOption);
        if ((hasFormatOption && formatOption != "ascii") || hasExtraToken(input)) {
            std::cout << "Invalid command\n";
            return;
        }

        if (saveImage(filename, image, hasFormatOption)) {
            std::cout << "Saved " << filename << '\n';
        } else {
            std::cout << "Failed to save " << filename << '\n';
        }

        return;
    }

    if (command == "EXIT") {
        if (hasExtraToken(input)) {
            std::cout << "Invalid command\n";
            return;
        }

        if (image.empty()) {
            std::cout << "No image loaded\n";
            return;
        }

        shouldExit = true;
        return;
    }

    std::cout << "Invalid command\n";
}

int main()
{
    Image image;
    Selection selection{{-1, -1}, {-1, -1}};
    bool shouldExit = false;
    std::string line;

    while (!shouldExit && std::getline(std::cin, line)) {
        handleCommand(line, image, selection, shouldExit);
    }

    return 0;
}
