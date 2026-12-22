#include "image.h"

#include <cctype>
#include <fstream>
#include <limits>
#include <string>
#include <utility>

bool readToken(std::istream& input, std::string& token)
{
    token.clear();
    char character = '\0';

    while (input.get(character)) {
        if (std::isspace(static_cast<unsigned char>(character))) {
            continue;
        }

        if (character == '#') {
            std::string comment;
            std::getline(input, comment);
            continue;
        }

        token.push_back(character);
        break;
    }

    if (token.empty()) {
        return false;
    }

    while (input.get(character)) {
        if (std::isspace(static_cast<unsigned char>(character))) {
            if (character == '\r' && input.peek() == '\n') {
                input.get();
            }

            break;
        }

        if (character == '#') {
            std::string comment;
            std::getline(input, comment);
            break;
        }

        token.push_back(character);
    }

    return true;
}

bool parsePositiveInt(const std::string& token, int& value)
{
    try {
        std::size_t parsedLength = 0;
        const int parsedValue = std::stoi(token, &parsedLength);

        if (parsedLength != token.size() || parsedValue <= 0) {
            return false;
        }

        value = parsedValue;
        return true;
    } catch (...) {
        return false;
    }
}

bool parsePixelValue(std::istream& input, int maxValue, int& value)
{
    std::string token;
    if (!readToken(input, token)) {
        return false;
    }

    try {
        std::size_t parsedLength = 0;
        const int parsedValue = std::stoi(token, &parsedLength);
        if (parsedLength != token.size() || parsedValue < 0 || parsedValue > maxValue) {
            return false;
        }

        value = parsedValue;
        return true;
    } catch (...) {
        return false;
    }
}

bool readBinaryValue(std::istream& input, int maxValue, int& value)
{
    char byte = '\0';
    if (!input.get(byte)) {
        return false;
    }

    value = static_cast<unsigned char>(byte);
    return value <= maxValue;
}

bool Image::empty() const
{
    return width <= 0 || height <= 0 || pixels.empty() || pixels.front().empty();
}

bool loadImage(const std::string& filename, Image& image)
{
    std::ifstream input(filename, std::ios::binary);
    if (!input) {
        image = Image{};
        return false;
    }

    std::string format;
    std::string widthToken;
    std::string heightToken;
    std::string maxValueToken;

    if (!readToken(input, format) ||
        !readToken(input, widthToken) ||
        !readToken(input, heightToken) ||
        !readToken(input, maxValueToken)) {
        image = Image{};
        return false;
    }

    Image loadedImage;
    if (format == "P2") {
        loadedImage.is_color = false;
        loadedImage.is_binary = false;
    } else if (format == "P3") {
        loadedImage.is_color = true;
        loadedImage.is_binary = false;
    } else if (format == "P5") {
        loadedImage.is_color = false;
        loadedImage.is_binary = true;
    } else if (format == "P6") {
        loadedImage.is_color = true;
        loadedImage.is_binary = true;
    } else {
        image = Image{};
        return false;
    }

    if (!parsePositiveInt(widthToken, loadedImage.width) ||
        !parsePositiveInt(heightToken, loadedImage.height) ||
        !parsePositiveInt(maxValueToken, loadedImage.max_value) ||
        loadedImage.max_value > 255) {
        image = Image{};
        return false;
    }

    const auto width = static_cast<std::size_t>(loadedImage.width);
    const auto height = static_cast<std::size_t>(loadedImage.height);
    if (height > std::vector<std::vector<Color>>().max_size() ||
        width > std::vector<Color>().max_size() ||
        (height != 0 && width > std::numeric_limits<std::size_t>::max() / height)) {
        image = Image{};
        return false;
    }

    loadedImage.pixels.assign(height, std::vector<Color>(width));

    for (int row = 0; row < loadedImage.height; ++row) {
        for (int col = 0; col < loadedImage.width; ++col) {
            Color pixel;
            if (loadedImage.is_binary) {
                if (!readBinaryValue(input, loadedImage.max_value, pixel.r)) {
                    image = Image{};
                    return false;
                }

                if (loadedImage.is_color) {
                    if (!readBinaryValue(input, loadedImage.max_value, pixel.g) ||
                        !readBinaryValue(input, loadedImage.max_value, pixel.b)) {
                        image = Image{};
                        return false;
                    }
                } else {
                    pixel.g = pixel.r;
                    pixel.b = pixel.r;
                }
            } else {
                if (!parsePixelValue(input, loadedImage.max_value, pixel.r)) {
                    image = Image{};
                    return false;
                }
                if (loadedImage.is_color) {
                    if (!parsePixelValue(input, loadedImage.max_value, pixel.g) ||
                        !parsePixelValue(input, loadedImage.max_value, pixel.b)) {
                        image = Image{};
                        return false;
                    }
                } else {
                    pixel.g = pixel.r;
                    pixel.b = pixel.r;
                }
            }

            loadedImage.pixels[row][col] = pixel;
        }
    }

    image = std::move(loadedImage);
    return true;
}

bool saveImage(const std::string& filename, const Image& image, bool ascii)
{
    if (image.empty()) {
        return false;
    }

    std::ofstream output(filename, std::ios::binary);
    if (!output) {
        return false;
    }

    if (image.is_color) {
        output << (ascii ? "P3\n" : "P6\n");
    } else {
        output << (ascii ? "P2\n" : "P5\n");
    }
    output << image.width << ' ' << image.height << '\n';
    output << image.max_value << '\n';

    for (int row = 0; row < image.height; ++row) {
        for (int col = 0; col < image.width; ++col) {
            const Color& pixel = image.pixels[row][col];
            if (ascii) {
                output << pixel.r;
                if (image.is_color) {
                    output << ' ' << pixel.g << ' ' << pixel.b;
                }
                if (col + 1 < image.width) {
                    output << ' ';
                }
            } else {
                output.put(static_cast<char>(pixel.r));
                if (image.is_color) {
                    output.put(static_cast<char>(pixel.g));
                    output.put(static_cast<char>(pixel.b));
                }
            }
        }
        if (ascii) {
            output << '\n';
        }
    }

    return static_cast<bool>(output);
}
