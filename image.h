#pragma once

#include <string>
#include <vector>

#include "color.h"

struct Image {
    int width = 0;
    int height = 0;
    int max_value = 255;
    bool is_color = false;
    bool is_binary = false;
    std::vector<std::vector<Color>> pixels;

    bool empty() const;
};

bool loadImage(const std::string& filename, Image& image);
bool saveImage(const std::string& filename, const Image& image, bool ascii);
