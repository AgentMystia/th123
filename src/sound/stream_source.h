#pragma once

#include "io/resource_reader.h"

#include <mmsystem.h>

// The code uses just the identification header of the current logical stream.
struct StreamInfo {
    int version;
    int channels;
    long rate;
};

struct StreamCallbacks {
    size_t (*read)(void*, size_t, size_t, void*);
    int (*seek)(void*, __int64, int);
    int (*close)(void*);
    long (*tell)(void*);
};
extern StreamCallbacks g_StreamCallbacks;

class StreamSource : public ResourceReader {
public:
    enum { kBlockSize = 0x8000 };

    StreamSource() : size(0) {}
    bool Open(const char* path);
    void Close();

    // Fill one fixed-size block. A short read is zero-padded and the return
    // value counts only bytes actually read.
    DWORD Read(char* output);

    DWORD size;
    DWORD offset;
    unsigned char unknown_0c[4];
    unsigned char decoder[0x2d0];
    StreamInfo* info;
    unsigned char unknown_2e4[0x1004];
    double loop_start;
    double loop_end;
    WAVEFORMATEX format;
};

TH123_SIZE(StreamCallbacks, 0x10);
TH123_SIZE(StreamSource, 0x1310);
TH123_OFFSET(StreamSource, decoder, 0x10);
TH123_OFFSET(StreamSource, info, 0x2e0);
TH123_OFFSET(StreamSource, loop_start, 0x12e8);
TH123_OFFSET(StreamSource, format, 0x12f8);
