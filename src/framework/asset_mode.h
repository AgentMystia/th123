#pragma once

#include "layout.h"

struct Palette;

// Resource loaders choose their input format when the application starts.
struct AssetMode {
    bool LoadPalette(const char* path, Palette* palette, unsigned char depth);

    bool use_converted;
};

TH123_SIZE(AssetMode, 1);

extern AssetMode g_AssetMode;
