#pragma once

#include "battle/effect_sprite.h"

// Six 60-degree sectors, evaluated as doubles. Alpha is unchanged.
__forceinline void ApplyHue(EffectColor& color, int hue) {
    if (hue <= 59) {
        color.red = 255;
        color.green = static_cast<unsigned char>(hue / 60.0 * 255);
        color.blue = 0;
    } else if (hue <= 119) {
        color.red = static_cast<unsigned char>(255 - (hue - 60.0) / 60.0 * 255);
        color.green = 255;
        color.blue = 0;
    } else if (hue <= 179) {
        color.green = 255;
        color.blue = static_cast<unsigned char>((hue - 120.0) / 60.0 * 255);
        color.red = 0;
    } else if (hue <= 239) {
        color.blue = 255;
        color.green = static_cast<unsigned char>(255 - (hue - 180.0) / 60.0 * 255);
        color.red = 0;
    } else if (hue <= 299) {
        color.blue = 255;
        color.red = static_cast<unsigned char>((hue - 240.0) / 60.0 * 255);
        color.green = 0;
    } else if (hue <= 359) {
        color.red = 255;
        color.green = 0;
        color.blue = static_cast<unsigned char>(255 - (hue - 300.0) / 60.0 * 255);
    }
}
