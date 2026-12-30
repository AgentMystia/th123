// Exercise file selection, row layout and palette conversion without a device.
#include "image_fixture.h"
#include "bitmap_files.h"

extern "C" HRESULT WINAPI D3DXCreateTexture(IDirect3DDevice9*, UINT, UINT, UINT, DWORD,
                                            D3DFORMAT, D3DPOOL, IDirect3DTexture9**) {
    assert(false);
    return E_NOTIMPL;
}

namespace {

template<class Pixel>
void CheckImage(const CBitmapData& image, int depth, const Pixel* expected) {
    assert(image.depth == depth && image.width == 3 && image.height == 2 && image.stride == 4);
    assert(image.pixels && !image.size);
    for (int y = 0; y < image.height; ++y) {
        assert(!memcmp(image.pixels + y * image.stride * sizeof(Pixel),
                       expected + y * image.width, image.width * sizeof(Pixel)));
    }
}

void CheckIndexed() {
    const unsigned char indices[] = {0, 1, 2, 2, 1, 0};
    BitmapView view = {3, 2, 3, 8, 0, indices};
    RGBQUAD colors[256] = {};
    colors[0].rgbBlue = 0x89;
    colors[0].rgbRed = 0xf1;
    colors[1].rgbGreen = 0xff;
    colors[2].rgbBlue = 0x90;
    colors[2].rgbRed = 0x45;
    colors[2].rgbGreen = 0x67;
    WriteBitmap("indexed.bmp", view, colors);

    // Supplying a palette defers the indexed lookup to texture upload.
    unsigned short palette[256] = {};
    CBitmapData indexed;
    indexed.palette = palette;
    assert(indexed.Load("indexed.bmp") && indexed.palette == palette);
    CheckImage(indexed, 8, indices);

    CBitmapData packed;
    assert(packed.Load("indexed.bmp"));
    const unsigned short words[] = {0x7811, 0x83e0, 0xa192, 0xa192, 0x83e0, 0x7811};
    CheckImage(packed, 16, words);

    // Asking for 32 bits on an indexed BMP selects the 24-bit path.
    CBitmapData rgb;
    rgb.depth = 32;
    assert(rgb.Load("indexed.bmp"));
    const unsigned int values[] = {0x00f10089, 0xff00ff00, 0xff456790,
                                   0xff456790, 0xff00ff00, 0x00f10089};
    CheckImage(rgb, 24, values);
}

void CheckDirect() {
    const unsigned int data[] = {0, 0x2200ff00, 0x337799ab, 0x44010203, 0xff556677, 0x88123456};
    BitmapView view = {3, 2, 3, 24, 0, reinterpret_cast<const unsigned char*>(data)};
    WriteBitmap("rgb.bmp", view);
    CBitmapData rgb;
    assert(rgb.Load("rgb.bmp"));
    const unsigned int opaque[] = {0xff000000, 0, 0xff7799ab,
                                   0xff010203, 0xff556677, 0xff123456};
    CheckImage(rgb, 24, opaque);

    // The 16-bit path keys on black before reducing to five bits per channel.
    CBitmapData packed;
    packed.depth = 16;
    assert(packed.Load("rgb.bmp"));
    const unsigned short words[] = {0, 0x83e0, 0xba75, 0x8000, 0xa98e, 0x88ca};
    CheckImage(packed, 16, words);

    view.depth = 32;
    WriteBitmap("rgba.bmp", view);
    CBitmapData rgba;
    assert(rgba.Load("rgba.bmp"));
    CheckImage(rgba, 32, data);
}

void CheckConverted() {
    const unsigned char indices[] = {0, 1, 2, 3, 2, 1, 0, 4};
    BitmapView view = {3, 2, 4, 8, 0, indices};
    CBitmapData image;
    assert(!image.LoadConverted("missing.cv2") && !image.pixels);
    WriteConverted("raw.cv2", view);
    assert(image.LoadConverted("raw.cv2"));
    assert(image.depth == 8 && image.stride == 4 && !memcmp(image.pixels, indices, sizeof(indices)));

    const unsigned int data[] = {1, 2, 3, 4, 5, 6, 7, 8};
    view.depth = 24;
    view.pixels = reinterpret_cast<const unsigned char*>(data);
    WriteConverted("raw.cv2", view);
    assert(image.LoadConverted("raw.cv2"));
    assert(image.depth == 24 && !image.size && !memcmp(image.pixels, data, sizeof(data)));

    const unsigned short runs[] = {4, 0x8421, 2, 0x8000};
    view.depth = 16;
    view.pixels = reinterpret_cast<const unsigned char*>(runs);
    view.size = sizeof(runs);
    WriteConverted("run.cv2", view);
    assert(image.LoadConverted("run.cv2"));
    assert(image.depth == 16 && image.size == sizeof(runs));
    assert(!memcmp(image.pixels, runs, sizeof(runs)));
    assert(!image.LoadConverted("missing.cv2") && image.size == sizeof(runs));
    assert(!memcmp(image.pixels, runs, sizeof(runs)));
}

void WritePngFixture(unsigned char channels) {
    memset(&png_reader, 0, sizeof(png_reader));
    PngInfo& info = png_reader.info;
    info.width = 2;
    info.height = 2;
    info.bit_depth = 8;
    info.channels = channels;
    info.pixel_depth = 8 * channels;
    info.rowbytes = info.width * channels;
    CFileWriter file("test.png");
    assert(file.IsOpen() && file.Write(png_magic, sizeof(png_magic)));
    unsigned char rows[16];
    for (int i = 0; i < 16; ++i) {
        rows[i] = static_cast<unsigned char>(i + 1);
    }
    assert(file.Write(rows, info.rowbytes * info.height));
}

void CheckPng() {
    CBitmapData rgb;
    assert(!rgb.LoadPng("missing.png") && !rgb.Load("missing.bmp"));
    WritePngFixture(3);
    assert(rgb.Load("test.png"));
    assert(!png_reader.active && png_reader.destroys == 1 && png_reader.ends == 1);
    assert(png_reader.rows == 2 && rgb.depth == 24);
    assert(rgb.width == 2 && rgb.stride == 2 && rgb.height == 2);
    const unsigned char expected[] = {1, 2, 3, 255, 4, 5, 6, 255,
                                      7, 8, 9, 255, 10, 11, 12, 255};
    assert(!memcmp(rgb.pixels, expected, sizeof(expected)));

    CBitmapData rgba;
    WritePngFixture(4);
    assert(rgba.LoadPng("test.png") && rgba.depth == 32 && rgba.stride == 2);
    assert(png_reader.rows == 2 && png_reader.destroys == 1 && png_reader.ends == 1);
    for (int i = 0; i < 16; ++i) {
        assert(rgba.pixels[i] == i + 1);
    }
}

void CheckPngFailures() {
    CBitmapData image;
    assert(!image.LoadPng("rgba.bmp") && !image.pixels);
    WritePngFixture(3);
    png_reader.fail_reader = true;
    assert(!image.Load("test.png") && !png_reader.destroys);
    png_reader.fail_reader = false;
    png_reader.fail_info = true;
    assert(!image.Load("test.png") && png_reader.destroys == 1 && !png_reader.active);
    png_reader.fail_info = false;
    png_reader.info.interlace = 1;
    assert(!image.Load("test.png") && png_reader.destroys == 2 && !png_reader.active);
    assert(!png_reader.rows && !png_reader.ends && !image.pixels);

    WritePngFixture(1);
#ifdef TH123_MATCH_RETAIL_LAYOUT
    assert(image.Load("test.png") && image.depth == 8 && png_reader.ends == 1);
#else
    assert(!image.Load("test.png"));
#endif
    assert(!png_reader.rows && !image.pixels && png_reader.destroys == 1);
}

void CheckBitmapPalette() {
    g_AssetMode.use_converted = false;
    Palette palette;
    assert(!g_AssetMode.LoadPalette("missing.bmp", &palette, 16));
    assert(!g_AssetMode.LoadPalette("indexed.bmp", &palette, 8));
    assert(!g_AssetMode.LoadPalette("rgba.bmp", &palette, 16));
    assert(!g_AssetMode.LoadPalette("raw.cv2", &palette, 16));
    assert(!palette.colors && !palette.depth);

    assert(g_AssetMode.LoadPalette("indexed.bmp", &palette, 16));
    assert(palette.depth == 16);
    const unsigned short* packed = reinterpret_cast<const unsigned short*>(palette.colors);
    assert(packed[0] == 0x7811 && packed[1] == 0x83e0 && packed[2] == 0xa192);
    assert(packed[255] == 0x8000);

    // The full-color palette puts red in the low byte, unlike decoded BMP pixels.
    for (int depth = 24; depth <= 32; depth += 8) {
        assert(g_AssetMode.LoadPalette("indexed.bmp", &palette, static_cast<unsigned char>(depth)));
        const unsigned int* colors = reinterpret_cast<const unsigned int*>(palette.colors);
        assert(palette.depth == depth && colors[0] == 0x008900f1);
        assert(colors[1] == 0xff00ff00 && colors[2] == 0xff906745);
        assert(colors[255] == 0xff000000);
        assert(!g_AssetMode.LoadPalette("rgba.bmp", &palette, 16));
        assert(colors == reinterpret_cast<const unsigned int*>(palette.colors));
        assert(palette.depth == depth);
    }
}

void CheckConvertedPalette() {
    g_AssetMode.use_converted = true;
    Palette palette;
    assert(!g_AssetMode.LoadPalette("missing.bmp", &palette, 16));
    unsigned char colors[1024];
    for (size_t i = 0; i < sizeof(colors); ++i) {
        colors[i] = static_cast<unsigned char>(i * 13 + 7);
    }
    for (unsigned char depth = 16; depth <= 32; depth += 8) {
        DWORD bytes = depth == 16 ? 512 : 1024;
        {
            CFileWriter file("sheet.pal");
            assert(file.Write(&depth, sizeof(depth)) && file.Write(colors, bytes));
        }
        // A converted palette supplies its own depth.
        assert(g_AssetMode.LoadPalette("sheet.bmp", &palette, 8));
        assert(palette.depth == depth && !memcmp(palette.colors, colors, bytes));
        assert(!g_AssetMode.LoadPalette("missing.bmp", &palette, 16));
        assert(!memcmp(palette.colors, colors, bytes));
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    assert(!g_AssetMode.LoadPalette("x", &palette, 16));
    for (unsigned char invalid = 8; invalid <= 16; invalid += 8) {
        {
            CFileWriter file("sheet.pal");
            assert(file.Write(&invalid, 1));
        }
        assert(!g_AssetMode.LoadPalette("sheet.bmp", &palette, 16) && !palette.colors);
    }
#endif
    g_AssetMode.use_converted = false;
}

#ifndef TH123_MATCH_RETAIL_LAYOUT
void CheckIncompleteInput() {
    {
        CFileWriter file("cut.bmp");
        const WORD magic = 0x4d42;
        assert(file.Write(&magic, sizeof(magic)));
    }
    Palette palette;
    assert(!g_AssetMode.LoadPalette("cut.bmp", &palette, 32) && !palette.colors);
    CBitmapData image;
    assert(!image.Load("cut.bmp") && !image.pixels);
    {
        CFileWriter file("cut.bmp");
        BITMAPFILEHEADER header = {};
        BITMAPINFOHEADER info = {};
        header.bfType = 0x4d42;
        header.bfOffBits = sizeof(header) + sizeof(info);
        info.biSize = sizeof(info);
        info.biWidth = 3;
        info.biHeight = 2;
        info.biPlanes = 1;
        info.biBitCount = 32;
        assert(file.Write(&header, sizeof(header)) && file.Write(&info, sizeof(info)));
    }
    assert(!image.Load("cut.bmp") && !image.pixels);
    {
        CFileWriter file("cut.cv2");
        const unsigned char depth = 8;
        const unsigned int fields[] = {3, 2, 4, 0};
        assert(file.Write(&depth, 1) && file.Write(fields, sizeof(fields)));
    }
    assert(!image.LoadConverted("cut.cv2") && !image.pixels);
    WritePngFixture(3);
    {
        CFileWriter file("cut.png");
        assert(file.Write(png_magic, sizeof(png_magic)));
    }
    assert(!image.LoadPng("cut.png") && !image.pixels && png_reader.destroys == 1);
}
#endif

} // namespace

int main() {
    CheckIndexed();
    CheckDirect();
    CheckConverted();
    CheckPng();
    CheckPngFailures();
    CheckBitmapPalette();
    CheckConvertedPalette();
#ifndef TH123_MATCH_RETAIL_LAYOUT
    CheckIncompleteInput();
#endif
    return 0;
}
