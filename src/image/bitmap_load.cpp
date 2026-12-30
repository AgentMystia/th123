#include <new>
#include "image/png_reader.h"
#include "texture/bitmap.h"
#include "image/bitmap_input.h"

#ifndef TH123_MATCH_RETAIL_LAYOUT
#include <climits>
#include <cstring>

// The game assets are complete, bottom-up bitmaps. Limit the ordinary
// build to layouts the row converters below can read and represent.
static bool SupportsBitmap(const unsigned char* file, DWORD bytes) {
    const BITMAPFILEHEADER* header = reinterpret_cast<const BITMAPFILEHEADER*>(file);
    const BITMAPINFOHEADER* info = reinterpret_cast<const BITMAPINFOHEADER*>(header + 1);
    const unsigned int bits = info->biBitCount;
    if ((bits != 8 && bits != 24 && bits != 32) || info->biCompression != BI_RGB ||
        info->biPlanes != 1 || info->biSize != sizeof(*info)) {
        return false;
    }
    const int w = info->biWidth;
    const int h = info->biHeight;
    if (w <= 0 || h <= 0 || w > INT_MAX / 32 || w + 3 > INT_MAX / 4 / h) {
        return false;
    }
    const DWORD row = (w * bits / 8 + 3) & ~3u;
    const DWORD colors = bits == 8 ? 256 * sizeof(RGBQUAD) : 0;
    const DWORD offset = header->bfOffBits;
    return offset >= sizeof(*header) + sizeof(*info) + colors &&
           offset <= bytes && row <= (bytes - offset) / h;
}

static bool SupportsConverted(const CBitmapData& image, DWORD bytes) {
    if (image.width <= 0 || image.height <= 0 || image.stride < image.width ||
        (image.depth != 8 && image.depth != 16 && image.depth != 24 && image.depth != 32)) {
        return false;
    }
    // Indexed CV2 stores a bit count until the last division by eight.
    const int units = image.depth >= 24 ? 4 : image.depth;
    if (image.stride > INT_MAX / units / image.height) {
        return false;
    }
    if (image.size) {
        return image.size <= bytes;
    }
    const unsigned int raw = image.stride * image.height * units;
    return (image.depth >= 24 ? raw : raw / 8) <= bytes;
}

static bool SupportsPng(const PngInfo& info) {
    return info.width && info.height && info.bit_depth == 8 &&
           (info.channels == 3 || info.channels == 4) &&
           info.pixel_depth == info.channels * 8 &&
           info.width <= INT_MAX / 16 / info.height &&
           info.rowbytes == info.width * info.channels;
}
#endif

static __forceinline void ReleasePixels(unsigned char*& pixels) {
    if (pixels) {
        delete[] pixels;
        pixels = 0;
    }
}

bool CBitmapData::LoadConverted(const char* path) {
    BitmapInput input;
    if (!input.Open(path)) {
        return false;
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    const DWORD bytes = input.reader->GetSize();
    const DWORD header = sizeof(depth) + sizeof(width) + sizeof(height) + sizeof(stride) + sizeof(size);
    if (bytes < header || bytes == INVALID_FILE_SIZE) {
        return false;
    }
#endif
    ReadBitmapData(input, &depth, sizeof(depth));
    ReadBitmapData(input, &width, sizeof(width));
    ReadBitmapData(input, &height, sizeof(height));
    ReadBitmapData(input, &stride, sizeof(stride));
    ReadBitmapData(input, &size, sizeof(size));
#ifndef TH123_MATCH_RETAIL_LAYOUT
    if (input.failed || !SupportsConverted(*this, bytes - header)) {
        return false;
    }
#endif

    if (size > 0) {
        ReleasePixels(pixels);
        pixels = new unsigned char[size];
        ReadBitmapData(input, pixels, size);
    } else if (depth >= 24) {
        ReleasePixels(pixels);
        pixels = new unsigned char[stride * height * 4];
        ReadBitmapData(input, pixels, stride * height * 4);
    } else {
        ReleasePixels(pixels);
        pixels = new unsigned char[depth * stride * height / 8];
        ReadBitmapData(input, pixels, depth * stride * height / 8);
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    if (input.failed) {
        ReleasePixels(pixels);
        return false;
    }
#endif
    return true;
}

void CBitmapData::ReadPngData(PngReader* png, unsigned char* data, size_t bytes) {
    BitmapInput* input = static_cast<BitmapInput*>(png_get_io_ptr(png));
    ReadBitmapData(*input, data, bytes);
}

bool CBitmapData::LoadPng(const char* path) {
    BitmapInput input;
    if (!input.Open(path)) {
        return false;
    }

    unsigned char header[4];
    ReadBitmapData(input, header, sizeof(header));
    if (png_sig_cmp(header, 0, sizeof(header)) != 0) {
        return false;
    }

    PngReader* png = png_create_read_struct("1.5.2", 0, 0, 0);
    if (!png) {
        return false;
    }
    PngInfo* info = png_create_info_struct(png);
    if (!info) {
        png_destroy_read_struct(&png, 0, 0);
        return false;
    }
    png_set_read_fn(png, &input, ReadPngData);
    png_set_sig_bytes(png, sizeof(header));
    png_read_info(png, info);
    png_set_bgr(png);

#ifndef TH123_MATCH_RETAIL_LAYOUT
    if (pixels || input.failed || !SupportsPng(*info)) {
        png_destroy_read_struct(&png, &info, 0);
        return false;
    }
#endif
    width = stride = info->width;
    height = info->height;
    depth = info->pixel_depth;
    // The reader uses four channels for the output step. Its scratch
    // allocations multiply this step by the source channel count again.
    const int bytes = static_cast<unsigned char>(info->bit_depth / 8 * 4);
    if (info->interlace) {
        png_destroy_read_struct(&png, &info, 0);
        return false;
    }

    unsigned int y = 0;
    int offset = 0;
    switch (depth) {
    case 32: {
        unsigned char* image = new unsigned char[info->channels * height * width * bytes];
        for (; y < info->height; ++y) {
            png_read_row(png, image + offset, 0);
            offset += width * bytes;
        }
        pixels = image;
        break;
    }
    case 24: {
        unsigned char* row = new unsigned char[info->channels * width * bytes];
        unsigned char* dst = new unsigned char[stride * height * 4];
        pixels = dst;
        for (; y < info->height; ++y) {
            png_read_row(png, row, 0);
            for (int x = 0; x < width; ++x) {
                dst[4 * x] = row[3 * x];
                dst[4 * x + 1] = row[3 * x + 1];
                dst[4 * x + 2] = row[3 * x + 2];
                dst[4 * x + 3] = 0xff;
            }
            dst += stride * 4;
        }
#ifndef TH123_MATCH_RETAIL_LAYOUT
        // The matching path preserves the original unfreed RGB scratch row.
        delete[] row;
#endif
        break;
    }
    }

    png_read_end(png, 0);
    png_destroy_read_struct(&png, &info, 0);
#ifndef TH123_MATCH_RETAIL_LAYOUT
    if (input.failed) {
        ReleasePixels(pixels);
        return false;
    }
#endif
    return true;
}

// Keep a moving row pointer for the indexed 16-bit path. Its lifetime
// inside the inlined loop also determines VC8's base and index registers.
static __forceinline void ExpandIndexed16(const CBitmapData& image, unsigned short* dst,
                                          const unsigned char* source, int pitch,
                                          const unsigned short* colors) {
    int x;
    int y = 0;
    if (y < image.height) {
        const unsigned char* row = source;
        do {
            for (x = 0; x < image.width; ++x) {
                dst[(image.height - y - 1) * image.stride + x] = colors[row[x]];
            }
            row += pitch;
        } while (++y < image.height);
    }
}

bool CBitmapData::Load(const char* path) {
    BitmapInput input;
    if (!input.Open(path)) {
        return false;
    }

    unsigned short* palette16 = 0;
    unsigned int* palette32 = 0;
    unsigned short magic;
    ReadBitmapData(input, &magic, sizeof(magic));
    if (magic != 0x4d42) {
        return LoadPng(path);
    }

    input.reader->Seek(0, FILE_BEGIN);
    DWORD bytes = input.reader->GetSize();
#ifndef TH123_MATCH_RETAIL_LAYOUT
    if (pixels || bytes == INVALID_FILE_SIZE ||
        bytes < sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER)) {
        return false;
    }
#endif
    unsigned char* file = new unsigned char[bytes];
    ReadBitmapData(input, file, bytes);
#ifndef TH123_MATCH_RETAIL_LAYOUT
    if (input.failed || !SupportsBitmap(file, bytes)) {
        delete[] file;
        return false;
    }
#endif
    BITMAPFILEHEADER* header = reinterpret_cast<BITMAPFILEHEADER*>(file);
    BITMAPINFO* info = reinterpret_cast<BITMAPINFO*>(header + 1);
    unsigned char* source = file + header->bfOffBits;
    unsigned char source_depth = static_cast<unsigned char>(info->bmiHeader.biBitCount);

    if (!depth) {
        depth = source_depth;
        if (depth < 8) {
            depth = 8;
        }
    }
    if (depth == 32 && source_depth <= 24) {
        depth = 24;
    }
    if (depth == 8 && !palette) {
        depth = 16;
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    if ((depth != 8 && depth != 16 && depth != 24 && depth != 32) ||
        (depth == 8 && source_depth != 8)) {
        delete[] file;
        return false;
    }
#endif
    width = info->bmiHeader.biWidth;
    height = info->bmiHeader.biHeight;
    stride = (width + 3) & ~3;
    // The BMP row pitch is in bytes. The destination stride is in pixels.
    int pitch = (source_depth * width / 8 + 3) & ~3;

    // Index zero is transparent but retains its color in both palettes.
    if (source_depth <= 8 && depth >= 16) {
        PALETTEENTRY entries[256];
        RGBQUAD* colors = info->bmiColors;
        for (int i = 0; i < (1 << source_depth); ++i) {
            entries[i].peRed = colors[i].rgbRed;
            entries[i].peGreen = colors[i].rgbGreen;
            entries[i].peBlue = colors[i].rgbBlue;
            entries[i].peFlags = colors[i].rgbReserved;
        }
        if (depth == 16) {
            palette16 = new unsigned short[256];
            for (int i = 0; i < 256; ++i) {
                palette16[i] = static_cast<unsigned short>(0x8000 |
                    ((entries[i].peRed >> 3) << 10) |
                    ((entries[i].peGreen >> 3) << 5) |
                    (entries[i].peBlue >> 3));
            }
            palette16[0] &= 0x7fff;
        } else if (depth == 24) {
            palette32 = new unsigned int[256];
            for (int i = 0; i < 256; ++i) {
                palette32[i] = entries[i].peBlue;
                palette32[i] |= entries[i].peGreen << 8;
                palette32[i] |= entries[i].peRed << 16;
                palette32[i] |= 0xff000000;
            }
            palette32[0] &= 0x00ffffff;
        }
    }

    // Flip the bottom-up source. Direct RGB uses black as the key for
    // 16 bits and pure green for 24 bits. A 32-bit source keeps its alpha.
    int x, y;
    switch (depth) {
    case 8: {
        unsigned char* dst = new unsigned char[stride * height];
        pixels = dst;
        for (y = 0; y < height; ++y) {
            for (x = 0; x < width; ++x) {
                dst[(height - y - 1) * stride + x] = source[pitch * y + x];
            }
        }
        break;
    }
    case 16: {
#ifdef TH123_MATCH_RETAIL_LAYOUT
        unsigned short* dst = new unsigned short[stride * height];
        pixels = reinterpret_cast<unsigned char*>(dst);
#else
        pixels = new unsigned char[stride * height * sizeof(unsigned short)];
        unsigned short* dst = reinterpret_cast<unsigned short*>(pixels);
#endif
        if (source_depth <= 8) {
            ExpandIndexed16(*this, dst, source, pitch, palette16);
        } else {
            for (y = 0; y < height; ++y) {
                for (x = 0; x < width; ++x) {
                    dst[(height - y - 1) * stride + x] = source[pitch * y + 3 * x] >> 3;
                    dst[(height - y - 1) * stride + x] |= (source[pitch * y + 3 * x + 1] >> 3) << 5;
                    dst[(height - y - 1) * stride + x] |= (source[pitch * y + 3 * x + 2] >> 3) << 10;
                    if (!(source[pitch * y + 3 * x] | source[pitch * y + 3 * x + 1] |
                          source[pitch * y + 3 * x + 2])) {
                        dst[(height - y - 1) * stride + x] &= 0x7fff;
                    } else {
                        dst[(height - y - 1) * stride + x] |= 0x8000;
                    }
                }
            }
        }
        break;
    }
    case 24: {
#ifdef TH123_MATCH_RETAIL_LAYOUT
        unsigned int* dst = new unsigned int[stride * height];
        pixels = reinterpret_cast<unsigned char*>(dst);
#else
        pixels = new unsigned char[stride * height * sizeof(unsigned int)];
        unsigned int* dst = reinterpret_cast<unsigned int*>(pixels);
#endif
        if (source_depth <= 8) {
            for (y = 0; y < height; ++y) {
                for (x = 0; x < width; ++x) {
                    dst[(height - y - 1) * stride + x] = palette32[source[pitch * y + x]];
                }
            }
        } else {
            for (y = 0; y < height; ++y) {
                for (x = 0; x < width; ++x) {
                    dst[(height - y - 1) * stride + x] = source[pitch * y + 3 * x];
                    dst[(height - y - 1) * stride + x] |= source[pitch * y + 3 * x + 1] << 8;
                    dst[(height - y - 1) * stride + x] |= source[pitch * y + 3 * x + 2] << 16;
                    if (source[pitch * y + 3 * x] == 0 && source[pitch * y + 3 * x + 1] == 255 &&
                        source[pitch * y + 3 * x + 2] == 0) {
                        dst[(height - y - 1) * stride + x] = 0;
                    } else {
                        dst[(height - y - 1) * stride + x] |= 0xff000000;
                    }
                }
            }
        }
        break;
    }
    case 32: {
#ifdef TH123_MATCH_RETAIL_LAYOUT
        unsigned int* dst = new unsigned int[stride * height];
        pixels = reinterpret_cast<unsigned char*>(dst);
#else
        pixels = new unsigned char[stride * height * sizeof(unsigned int)];
        unsigned int* dst = reinterpret_cast<unsigned int*>(pixels);
#endif
        if (source_depth <= 8) {
            for (y = 0; y < height; ++y) {
                for (x = 0; x < width; ++x) {
                    dst[(height - y - 1) * stride + x] = palette32[source[pitch * y + x]];
                }
            }
        } else {
            for (y = 0; y < height; ++y) {
                for (x = 0; x < width; ++x) {
                    dst[(height - y - 1) * stride + x] =
                        reinterpret_cast<unsigned int*>(source + pitch * y)[x];
                }
            }
        }
        break;
    }
    }

    if (palette16) {
        delete[] palette16;
    } else if (palette32) {
        delete[] palette32;
    }
    delete[] file;
    return true;
}
