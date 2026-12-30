#pragma once

#include "image/png_reader.h"

#include <assert.h>
#include <string.h>

// A test double for the externally linked libpng calls. The input is a
// signature followed by synthetic, already unfiltered BGR(A) rows.
struct PngReader {
    PngInfo info;
    bool fail_reader;
    bool fail_info;
    bool active;
    bool bgr;
    int rows;
    int ends;
    int destroys;
    void* input;
    PngReadHandler read;
};

static PngReader png_reader;
static const unsigned char png_magic[] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};

int png_sig_cmp(const unsigned char* buffer, size_t start, size_t count) {
    assert(!start && count == 4);
    return memcmp(buffer, png_magic, count);
}

PngReader* png_create_read_struct(const char* version, void* context,
                                  PngErrorHandler error, PngErrorHandler warning) {
    assert(!png_reader.active && !strcmp(version, "1.5.2") && !context && !error && !warning);
    if (png_reader.fail_reader) {
        return 0;
    }
    png_reader.active = true;
    return &png_reader;
}

PngInfo* png_create_info_struct(PngReader* png) {
    assert(png->active);
    return png->fail_info ? 0 : &png->info;
}

void png_destroy_read_struct(PngReader** png, PngInfo** info, PngInfo** end) {
    assert(*png == &png_reader && png_reader.active && !end);
    if (png_reader.fail_info) {
        assert(!info);
    } else {
        assert(*info == &png_reader.info);
        *info = 0;
    }
    *png = 0;
    png_reader.active = false;
    ++png_reader.destroys;
}

void* png_get_io_ptr(PngReader* png) {
    assert(png->active && png->input);
    return png->input;
}

void png_set_read_fn(PngReader* png, void* context, PngReadHandler read) {
    assert(png->active && context && read);
    png->input = context;
    png->read = read;
}

void png_set_sig_bytes(PngReader* png, int count) {
    assert(png->read && count == 4);
}

void png_read_info(PngReader* png, PngInfo* info) {
    assert(png->active && info == &png->info && png->read);
    unsigned char rest[4] = {};
    png->read(png, rest, sizeof(rest));
    assert(!memcmp(rest, png_magic + 4, sizeof(rest)));
}

void png_set_bgr(PngReader* png) {
    assert(png->active && !png->bgr);
    png->bgr = true;
}

void png_read_row(PngReader* png, unsigned char* row, unsigned char* display) {
    assert(png->active && png->bgr && row && !display);
    assert(static_cast<unsigned int>(png->rows) < png->info.height);
    png->read(png, row, png->info.rowbytes);
    ++png->rows;
}

void png_read_end(PngReader* png, PngInfo* end) {
    assert(png->active && !end && png->bgr);
    ++png->ends;
}
