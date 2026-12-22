#pragma once

#include <cmath>

inline int clampValue(int value, int lowerBound, int upperBound) {
    if (value < lowerBound) {
        return lowerBound;
    }

    if (value > upperBound) {
        return upperBound;
    }

    return value;
}
