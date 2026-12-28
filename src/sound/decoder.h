#pragma once

#include "sound/stream_source.h"

// External vorbisfile entry points. The decoder storage is opaque here.
extern "C" {
    int ov_open_callbacks(void*, void*, const char*, long, StreamCallbacks);
    StreamInfo* ov_info(void*, int);
    int ov_clear(void*);
    long ov_read(void*, char*, int, int, int, int, int*);
    double ov_time_tell(void*);
    int ov_time_seek(void*, double);
}
