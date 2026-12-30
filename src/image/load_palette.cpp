#include "framework/asset_mode.h"
#include "image/bitmap_input.h"
#include "texture/palette.h"

#include <cstring>

static __forceinline unsigned char* AllocateColors(unsigned int bytes) {
#ifdef TH123_MATCH_RETAIL_LAYOUT
    return new unsigned char[bytes];
#else
    // Palette's destructor releases the allocation with operator delete.
    return static_cast<unsigned char*>(::operator new(bytes));
#endif
}

bool Palette::Load(const char* path, unsigned char requested) {
    if (requested != 16 && requested != 24 && requested != 32) {
        return false;
    }
    BitmapInput input;
    if (!input.Open(path)) {
        return false;
    }

    BITMAPFILEHEADER header;
    BITMAPINFOHEADER info;
    // VC8 aligns the BMP input block on an eight-byte boundary.
    __declspec(align(8)) RGBQUAD table[256];
    ReadBitmapData(input, &header, sizeof(header));
    if (header.bfType != 0x4d42) {
        return false;
    }
    ReadBitmapData(input, &info, sizeof(info));
    if (info.biBitCount != 8) {
        return false;
    }
    ReadBitmapData(input, table, sizeof(table));
#ifndef TH123_MATCH_RETAIL_LAYOUT
    if (input.failed) {
        return false;
    }
#endif

    if (colors) {
        ::operator delete(colors);
        colors = 0;
    }
    depth = requested;
    if (depth == 16) {
        colors = AllocateColors(512);
        for (int i = 0; i < 256; ++i) {
            reinterpret_cast<unsigned short*>(colors)[i] = (table[i].rgbRed >> 3) << 10;
            reinterpret_cast<unsigned short*>(colors)[i] |= (table[i].rgbGreen >> 3) << 5;
            reinterpret_cast<unsigned short*>(colors)[i] |= table[i].rgbBlue >> 3;
            reinterpret_cast<unsigned short*>(colors)[i] |= 0x8000;
        }
        reinterpret_cast<unsigned short*>(colors)[0] &= 0x7fff;
    } else if (depth == 24 || depth == 32) {
        // These full-color palettes put red in the low byte.
        colors = AllocateColors(1024);
        for (int i = 0; i < 256; ++i) {
            reinterpret_cast<unsigned int*>(colors)[i] = table[i].rgbRed;
            reinterpret_cast<unsigned int*>(colors)[i] |= table[i].rgbGreen << 8;
            reinterpret_cast<unsigned int*>(colors)[i] |= table[i].rgbBlue << 16;
            reinterpret_cast<unsigned int*>(colors)[i] |= 0xff000000;
        }
        reinterpret_cast<unsigned int*>(colors)[0] &= 0x00ffffff;
    }
    return true;
}

bool Palette::LoadConverted(const char* path) {
    BitmapInput input;
    if (!input.Open(path)) {
        return false;
    }
    if (colors) {
        ::operator delete(colors);
#ifndef TH123_MATCH_RETAIL_LAYOUT
        colors = 0;
#endif
    }
    ReadBitmapData(input, &depth, sizeof(depth));
    if (depth == 16) {
        colors = AllocateColors(512);
        ReadBitmapData(input, colors, 512);
    } else if (depth == 24 || depth == 32) {
        colors = AllocateColors(1024);
        ReadBitmapData(input, colors, 1024);
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    if (!colors || input.failed) {
        ::operator delete(colors);
        colors = 0;
        return false;
    }
#endif
    return true;
}

bool AssetMode::LoadPalette(const char* path, Palette* palette, unsigned char depth) {
    if (use_converted) {
        char converted[MAX_PATH];
        size_t length = std::strlen(path);
#ifndef TH123_MATCH_RETAIL_LAYOUT
        if (length < 4 || length >= sizeof(converted)) {
            return false;
        }
#endif
        strcpy_s(converted, sizeof(converted), path);
        std::memcpy(converted + length - 4, ".pal", 4);
        return palette->LoadConverted(converted);
    }
    return palette->Load(path, depth);
}
