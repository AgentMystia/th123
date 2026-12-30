#include <new>
#include "io/text_resource.h"
#include "io/resource_reader.h"

// Keep the read status and the owned file together. The original trusts
// the length obtained at open time, including a short final read.
struct PlainTextInput {
    bool complete;
    ScopedResource stream;
};

bool TextResource::ReadPlain(const char* path) {
    PlainTextInput input;
    if (!input.stream.Open(path))
        return false;

    size = input.stream.reader->GetSize();
    if (size) {
#ifndef TH123_MATCH_RETAIL_LAYOUT
        if (size == INVALID_FILE_SIZE)
            return false;
#endif
        if (text)
            delete[] text;
#ifndef TH123_MATCH_RETAIL_LAYOUT
        text = 0;
#endif
        text = new char[size + 1];
        text[size] = 0;
        const DWORD bytes = size;
        char* const buffer = text;
#ifdef TH123_MATCH_RETAIL_LAYOUT
        input.stream.reader->Read(buffer, bytes);
#else
        input.complete = input.stream.reader->Read(buffer, bytes)
            && input.stream.reader->GetReadSize() == bytes;
        return input.complete;
#endif
    }
    input.complete = true;
    return input.complete;
}
