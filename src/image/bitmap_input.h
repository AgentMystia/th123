#pragma once

#include "io/resource_reader.h"

#include <cstring>

// A libpng read callback cannot report a short read through its return
// value. Keep the failure flag separately in the bounds-checked build.
#ifdef TH123_MATCH_RETAIL_LAYOUT
typedef ScopedResource BitmapInput;
#else
struct BitmapInput : ScopedResource {
    BitmapInput() : failed(false) {}

    bool failed;
};
#endif

static __forceinline void ReadBitmapData(BitmapInput& input, void* data, DWORD bytes) {
#ifdef TH123_MATCH_RETAIL_LAYOUT
    input.reader->Read(data, bytes);
#else
    if (input.failed || !input.reader->Read(data, bytes) || input.reader->GetReadSize() != bytes) {
        input.failed = true;
        std::memset(data, 0, bytes);
    }
#endif
}
