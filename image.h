#pragma once

#include <vector>
#include "color.h"

struct Image {
	int width, height;
	int max_value;
	std::vector<std::vector<Color>> pixels;
    bool is_color;
	bool is_binary;
};
