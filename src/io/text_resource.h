#pragma once

#include "layout.h"

// Owns the writable text until the parser has consumed it. A successful
// nonempty load appends a zero byte outside the reported size.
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
    bool Read(const char* path, const char* extension);
    bool ReadPlain(const char* path);
    // Converted resource handling is provided separately.
    bool ReadConverted(const char* path);

    TextResource(const TextResource&);
    TextResource& operator=(const TextResource&);
};

TH123_SIZE(TextResource, 8);
