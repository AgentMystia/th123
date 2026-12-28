#pragma once

#include "layout.h"

// The provider owns the choice of format. On success text is a
// zero-terminated allocation, released when the caller finishes parsing.
class TextResource {
public:
    TextResource() : text(0), size(0) {}
    ~TextResource() {
        if (text)
            delete[] text;
    }

    // CSV and scripts have distinct provider entry points.
    bool __fastcall Open(const char* path);
    bool __fastcall Load(const char* path);

    char* text;
    unsigned int size;

private:
    TextResource(const TextResource&);
    TextResource& operator=(const TextResource&);
};

TH123_SIZE(TextResource, 8);
