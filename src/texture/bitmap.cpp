#include <new>
#include "texture/bitmap.h"
#include <cstring>

CBitmapData::CBitmapData() {
    depth = 0;
    pixels = 0;
    palette = 0;
    size = 0;
}

CBitmapData::~CBitmapData() {
    if (pixels) {
        delete[] pixels;
    }
}

void CBitmapData::Assign(const BitmapView& source) {
    width = source.width;
    height = source.height;
    stride = source.stride;
    depth = source.depth;
    size = source.size;
    if (size > 0) {
        pixels = new unsigned char[size];
        std::memcpy(pixels, source.pixels, size);
    } else if (depth >= 24) {
        pixels = new unsigned char[stride * height * 4];
        std::memcpy(pixels, source.pixels, stride * height * 4);
    } else {
        pixels = new unsigned char[depth * stride * height / 8];
        std::memcpy(pixels, source.pixels, depth * stride * height / 8);
    }
}
