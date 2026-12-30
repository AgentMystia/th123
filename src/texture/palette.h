#pragma once

#include "layout.h"

#include <new>

// The active palette supplies the colors for indexed bitmaps.
struct Palette {
    Palette() : depth(0), colors(0) {}
    ~Palette() {
        if (colors) {
            ::operator delete(colors);
        }
    }

    unsigned char depth;
    unsigned char* colors;

private:
    friend struct AssetMode;

    bool Load(const char* path, unsigned char requested);
    bool LoadConverted(const char* path);

    Palette(const Palette&);
    Palette& operator=(const Palette&);
};

TH123_SIZE(Palette, 8);
TH123_OFFSET(Palette, colors, 4);

extern Palette g_Palette;
