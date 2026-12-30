#pragma once

#include "layout.h"

struct PngReader;

// A stride is measured in pixels. A nonzero size is the byte count of
// run-length encoded data. Raw 24-bit and 32-bit images both use four
// bytes per pixel in memory.
struct BitmapView {
    int width;
    int height;
    int stride;
    unsigned char depth;
    unsigned int size;
    const unsigned char* pixels;
};

class CBitmapData {
public:
    CBitmapData();
    virtual ~CBitmapData();
    virtual bool Load(const char* path);
    virtual bool LoadPng(const char* path);
    virtual bool LoadConverted(const char* path);

    // Requires an empty destination and a complete source buffer.
    virtual void Assign(const BitmapView& source);

    unsigned char depth;
    int width;
    int height;
    int stride;
    unsigned int size;
    const unsigned short* palette;
    unsigned char* pixels;

private:
    static void ReadPngData(PngReader* png, unsigned char* data, size_t bytes);

    CBitmapData(const CBitmapData&);
    CBitmapData& operator=(const CBitmapData&);
};

TH123_SIZE(BitmapView, 0x18);
TH123_OFFSET(BitmapView, pixels, 0x14);
TH123_SIZE(CBitmapData, 0x20);
TH123_OFFSET(CBitmapData, depth, 0x04);
TH123_OFFSET(CBitmapData, size, 0x14);
TH123_OFFSET(CBitmapData, palette, 0x18);
TH123_OFFSET(CBitmapData, pixels, 0x1c);
