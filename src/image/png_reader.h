#pragma once

#include "layout.h"

// The game links libpng 1.5.2 and reads this prefix of its png_info directly.
// The library owns both the full info structure and the read state.
struct PngReader;
struct PngInfo {
    unsigned int width;
    unsigned int height;
    unsigned int valid;
    unsigned int rowbytes;
    void* palette;
    unsigned short palette_size;
    unsigned short transparency_size;
    unsigned char bit_depth;
    unsigned char color_type;
    unsigned char compression;
    unsigned char filter;
    unsigned char interlace;
    unsigned char channels;
    unsigned char pixel_depth;
};

TH123_OFFSET(PngInfo, bit_depth, 0x18);
TH123_OFFSET(PngInfo, interlace, 0x1c);
TH123_OFFSET(PngInfo, pixel_depth, 0x1e);

typedef void (*PngErrorHandler)(PngReader*, const char*);
typedef void (*PngReadHandler)(PngReader*, unsigned char*, size_t);

extern "C" {
int png_sig_cmp(const unsigned char* buffer, size_t start, size_t count);
PngReader* png_create_read_struct(const char* version, void* context,
                                  PngErrorHandler error, PngErrorHandler warning);
PngInfo* png_create_info_struct(PngReader* png);
void png_destroy_read_struct(PngReader** png, PngInfo** info, PngInfo** end);
void* png_get_io_ptr(PngReader* png);
void png_set_read_fn(PngReader* png, void* context, PngReadHandler read);
void png_set_sig_bytes(PngReader* png, int count);
void png_read_info(PngReader* png, PngInfo* info);
void png_set_bgr(PngReader* png);
void png_read_row(PngReader* png, unsigned char* row, unsigned char* display);
void png_read_end(PngReader* png, PngInfo* end);
}
