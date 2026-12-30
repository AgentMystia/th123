#pragma once

#include "texture/bitmap.h"
#include "io/file.h"

#include <assert.h>

// The decoded fixture is top-down. BMP stores packed, bottom-up rows on
// DWORD boundaries, while CV2 keeps the decoder's original pixel stride.
static void WriteBitmap(const char* path, const BitmapView& image,
                        const RGBQUAD* colors = 0) {
    assert(image.depth == 8 || image.depth == 24 || image.depth == 32);
    assert(!image.size);
    CFileWriter file(path);
    assert(file.IsOpen());

    const DWORD palette_bytes = image.depth == 8 ? 256 * sizeof(RGBQUAD) : 0;
    const DWORD width = image.width * (image.depth / 8);
    const DWORD pitch = (width + 3) & ~3u;
    BITMAPFILEHEADER header = {};
    BITMAPINFOHEADER info = {};
    header.bfType = 0x4d42;
    header.bfOffBits = sizeof(header) + sizeof(info) + palette_bytes;
    header.bfSize = header.bfOffBits + image.height * pitch;
    info.biSize = sizeof(info);
    info.biWidth = image.width;
    info.biHeight = image.height;
    info.biPlanes = 1;
    info.biBitCount = image.depth;
    info.biSizeImage = image.height * pitch;
    assert(file.Write(&header, sizeof(header)));
    assert(file.Write(&info, sizeof(info)));
    if (palette_bytes) {
        RGBQUAD blank[256] = {};
        assert(file.Write(colors ? colors : blank, palette_bytes));
    }
    for (int y = image.height - 1; y >= 0; --y) {
        const unsigned char* row = image.pixels + y * image.stride * (image.depth == 8 ? 1 : 4);
        if (image.depth == 24) {
            for (int x = 0; x < image.width; ++x) {
                assert(file.Write(row + 4 * x, 3));
            }
        } else {
            assert(file.Write(row, width));
        }
        const DWORD padding = 0xcccccccc;
        assert(file.Write(&padding, pitch - width));
    }
}

static void WriteConverted(const char* path, const BitmapView& image) {
    CFileWriter file(path);
    assert(file.IsOpen());
    assert(file.Write(&image.depth, sizeof(image.depth)));
    assert(file.Write(&image.width, sizeof(image.width)));
    assert(file.Write(&image.height, sizeof(image.height)));
    assert(file.Write(&image.stride, sizeof(image.stride)));
    assert(file.Write(&image.size, sizeof(image.size)));
    unsigned int bytes = image.size;
    if (!bytes) {
        bytes = image.stride * image.height * (image.depth >= 24 ? 4 : image.depth / 8);
    }
    assert(file.Write(image.pixels, bytes));
}
