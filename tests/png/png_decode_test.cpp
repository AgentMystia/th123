// Read complete, synthetic PNGs through CBitmapData, libpng and the game's zlib.
#define TH123_TEST_LIBPNG
#include "../image/image_fixture.h"
#include "core/compression.h"
#include "core/zlib/zlib.h"
#include "png/libpng/png.h"

extern "C" HRESULT WINAPI D3DXCreateTexture(IDirect3DDevice9*, UINT, UINT, UINT, DWORD,
                                            D3DFORMAT, D3DPOOL, IDirect3DTexture9**) {
    assert(false);
    return E_NOTIMPL;
}

namespace {

void Write32(CFileWriter& file, unsigned n) {
    const unsigned char be[] = {
        static_cast<unsigned char>(n >> 24), static_cast<unsigned char>(n >> 16),
        static_cast<unsigned char>(n >> 8), static_cast<unsigned char>(n)
    };
    assert(file.Write(be, sizeof(be)));
}

void Chunk(CFileWriter& file, const char* tag, const unsigned char* bytes, unsigned size) {
    Write32(file, size);
    assert(file.Write(tag, 4));
    unsigned long crc = crc32(0, reinterpret_cast<const unsigned char*>(tag), 4);
    if (size) {
        assert(file.Write(bytes, size));
        crc = crc32(crc, bytes, size);
    }
    Write32(file, crc);
}

void WritePng(const char* path, unsigned char width, unsigned char height,
              unsigned char type, unsigned char interlace, unsigned char* raw, unsigned size) {
    CFileWriter file(path);
    const unsigned char signature[] = {137, 80, 78, 71, 13, 10, 26, 10};
    const unsigned char header[] = {0, 0, 0, width, 0, 0, 0, height, 8, type, 0, 0, interlace};
    assert(file.Write(signature, sizeof(signature)));
    Chunk(file, "IHDR", header, sizeof(header));
    unsigned char compressed[256];
    unsigned count = CompressBlock(raw, size, compressed, sizeof(compressed));
    assert(count > 2 && count <= sizeof(compressed));
    // Split the zlib stream across two IDAT chunks to exercise a second read.
    const unsigned split = count / 2;
    Chunk(file, "IDAT", compressed, split);
    Chunk(file, "IDAT", compressed + split, count - split);
    Chunk(file, "IEND", 0, 0);
}

void CheckMonthNames() {
    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, 0, 0, 0);
    assert(png);
    png_time date = {2009, 1, 15, 8, 3, 5};
    const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    for (; date.month <= 12; ++date.month) {
        char expected[] = "15 Jan 2009 08:03:05 +0000";
        memcpy(expected + 3, months + 3 * (date.month - 1), 3);
        const char* actual = png_convert_to_rfc1123(png, &date);
        assert(actual && !strcmp(actual, expected));
    }
    png_destroy_read_struct(&png, 0, 0);
}

void CheckRgb() {
    // Three pixels per row. Row two uses Sub, including a wrap at 255.
    unsigned char rgb[] = {
        0,  9, 20, 31, 40, 50, 60, 70, 80, 90,
        1, 250, 6, 10, 11, 12, 13, 14, 15, 16
    };
    WritePng("rgb.png", 3, 2, 2, 0, rgb, sizeof(rgb));
    CBitmapData image;
    assert(image.Load("rgb.png"));
    assert(image.depth == 24 && image.width == 3 && image.stride == 3 && image.height == 2);
    const unsigned char bgra[] = {
        31, 20, 9, 255, 60, 50, 40, 255, 90, 80, 70, 255,
        10, 6, 250, 255, 23, 18, 5, 255, 39, 33, 19, 255
    };
    assert(image.pixels && !memcmp(image.pixels, bgra, sizeof(bgra)));
}

void CheckRgba() {
    // None, Up, Average and Paeth with a non-opaque alpha channel.
    unsigned char rgba[] = {
        0,  4,  8, 12,  0,  24, 28, 32, 40,
        2,  4,  4,  4,  2,   4,  4,  4,  2,
        3,  4,  4,  4,  2,  10, 12, 14, 16,
        4,  0,  1,  2,  3,   4,  5,  6,  7
    };
    WritePng("rgba.png", 2, 4, 6, 0, rgba, sizeof(rgba));
    CBitmapData image;
    assert(image.LoadPng("rgba.png"));
    assert(image.depth == 32 && image.width == 2 && image.stride == 2 && image.height == 4);
    const unsigned char bgra[] = {
        12,  8, 4, 0, 32, 28, 24, 40,
        16, 12, 8, 2, 36, 32, 28, 42,
        12, 10, 8, 3, 38, 33, 28, 38,
        14, 11, 8, 6, 44, 38, 32, 45
    };
    assert(image.pixels && !memcmp(image.pixels, bgra, sizeof(bgra)));
}

void CheckInterlaced() {
    // A one-pixel Adam7 image has just the first pass.
    unsigned char rgba[] = {0, 1, 2, 3, 4};
    WritePng("interlaced.png", 1, 1, 6, 1, rgba, sizeof(rgba));
    CBitmapData image;
    assert(!image.LoadPng("interlaced.png") && !image.pixels);
}

} // namespace

int main() {
    CheckMonthNames();
    CheckRgb();
    CheckRgba();
    CheckInterlaced();
    return 0;
}
