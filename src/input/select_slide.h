#pragma once

#include "core/math.h"

static __forceinline float SelectionSlide(int frames) {
    if (frames <= 0) {
        return 0;
    }
    if (frames >= 15) {
        return 1;
    }
    return Square(static_cast<float>(frames / 15.0));
}
