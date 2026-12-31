#include <new>
#include "io/text_resource.h"
#include "framework/asset_mode.h"

#include <windows.h>
#include <cstring>

bool TextResource::Read(const char* path, const char* extension) {
    if (!g_AssetMode.use_converted) {
        if (!ReadPlain(path))
            return false;
#ifndef TH123_MATCH_RETAIL_LAYOUT
        // A fresh reader leaves text null for an empty file. Both parsers
        // expect a valid, writable string even if there are no records.
        if (!text) {
            text = new char[1];
            text[0] = 0;
        }
#endif
        return true;
    }

    char converted[MAX_PATH];
    const size_t length = std::strlen(path);
    if (length < 4 || length >= sizeof(converted))
        return false;
    strcpy_s(converted, sizeof(converted), path);
    std::memcpy(converted + length - 4, extension, 4);
    if (!ReadConverted(converted))
        return false;
#ifndef TH123_MATCH_RETAIL_LAYOUT
    if (!text) {
        text = new char[1];
        text[0] = 0;
    }
#endif
    return true;
}

bool __fastcall TextResource::Open(const char* path) {
    return Read(path, ".cv1");
}

bool __fastcall TextResource::Load(const char* path) {
    return Read(path, ".cv0");
}
