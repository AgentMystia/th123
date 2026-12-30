#pragma once

#include "image/texture_upload.h"
#include "texture/bitmap.h"

// A run is a count and a pixel value in source units. Runs continue across
// scanlines, while the output pitch includes the device's row padding.
// Keeping the two direct-color runs in this switch preserves the private VC8
// calling convention used by the bitmap upload loop.
inline void __stdcall CTextureManager::Upload::CopyPixels(
    const CBitmapData& bitmap, void* pixels, unsigned char depth, unsigned int pitch) {
    if (bitmap.size) {
        switch (depth) {
        case 8: {
            pitch >>= 1;
            const unsigned char* source = bitmap.pixels;
            unsigned short* output = static_cast<unsigned short*>(pixels);
            unsigned int index = 0;
            unsigned int offset = 0;
            unsigned int count = source[0];
            unsigned short color = bitmap.palette[source[1]];
            for (int y = 0; y < bitmap.height; ++y) {
                for (int x = 0; x < bitmap.width; ++x) {
                    output[x + pitch * y] = color;
                    if (++index >= count) {
                        offset += 2;
                        // Indexed runs retain a one-pixel overrun on a zero count.
                        index = index > count;
                        if (x == bitmap.width - 1 && y == bitmap.height - 1) {
                            break;
                        }
                        count = source[offset];
                        color = bitmap.palette[source[offset + 1]];
                    }
                }
            }
            break;
        }
        case 16: {
            pitch >>= 1;
            const unsigned short* source = reinterpret_cast<const unsigned short*>(bitmap.pixels);
            unsigned short* output = static_cast<unsigned short*>(pixels);
            int index = 0;
            int offset = 0;
            int count = source[0];
            unsigned short color = source[1];
            for (int y = 0; y < bitmap.height; ++y) {
                for (int x = 0; x < bitmap.width; ++x) {
                    output[x + pitch * y] = color;
                    if (++index >= count) {
                        offset += 2;
                        index = 0;
                        if (x == bitmap.width - 1 && y == bitmap.height - 1) {
                            break;
                        }
                        count = source[offset];
                        color = source[offset + 1];
                    }
                }
            }
            break;
        }
        case 24:
        case 32: {
            pitch >>= 2;
            const unsigned int* source = reinterpret_cast<const unsigned int*>(bitmap.pixels);
            unsigned int* output = static_cast<unsigned int*>(pixels);
            int index = 0;
            int offset = 0;
            int count = source[0];
            unsigned int color = source[1];
            for (int y = 0; y < bitmap.height; ++y) {
                for (int x = 0; x < bitmap.width; ++x) {
                    output[x + pitch * y] = color;
                    if (++index >= count) {
                        offset += 2;
                        index = 0;
                        if (x == bitmap.width - 1 && y == bitmap.height - 1) {
                            break;
                        }
                        count = source[offset];
                        color = source[offset + 1];
                    }
                }
            }
            break;
        }
        }
    } else {
        switch (depth) {
        case 8: {
            unsigned short* output = static_cast<unsigned short*>(pixels);
            const unsigned char* source = bitmap.pixels;
            pitch >>= 1;
            for (int y = 0; y < bitmap.height; ++y) {
                for (int x = 0; x < bitmap.width; ++x) {
                    output[x] = bitmap.palette[source[x]];
                }
                output += pitch;
                source += bitmap.stride;
            }
            break;
        }
        case 16: {
            const unsigned int* source = reinterpret_cast<const unsigned int*>(bitmap.pixels);
            unsigned int* output = static_cast<unsigned int*>(pixels);
            pitch >>= 2;
            // The original copies complete pairs, leaving an odd last pixel intact.
            int pairs = bitmap.width >> 1;
            int stride = bitmap.stride >> 1;
            for (int y = 0; y < bitmap.height; ++y) {
                for (int x = 0; x < pairs; ++x) {
                    output[x] = source[x];
                }
                output += pitch;
                source += stride;
            }
            break;
        }
        case 24:
        case 32: {
            const unsigned int* source = reinterpret_cast<const unsigned int*>(bitmap.pixels);
            unsigned int* output = static_cast<unsigned int*>(pixels);
            pitch >>= 2;
            for (int y = 0; y < bitmap.height; ++y) {
                for (int x = 0; x < bitmap.width; ++x) {
                    output[x] = source[x];
                }
                output += pitch;
                source += bitmap.stride;
            }
            break;
        }
        }
    }
}
