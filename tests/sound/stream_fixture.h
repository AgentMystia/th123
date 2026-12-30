#pragma once

#include "framework/asset_mode.h"
#include "sound/decoder.h"
#include "sound/stream.h"
#include "sound/stream_buffer.h"
#include "sound/wave.h"

#include <assert.h>
#include <string.h>

// Select only loose files under this test's temporary working directory.
bool ScopedResource::Open(const char* path) {
    assert(!reader);
    reader = new CFileReader(path);
    if (reader->IsOpen())
        return true;
    delete reader;
    reader = 0;
    return false;
}

AssetMode g_AssetMode;
StreamManager g_Streams;
StreamCallbacks g_StreamCallbacks;

// All the live objects must have been destroyed by StreamManager::Shutdown.
template<> CHandleManagerEx<BgmBuffer>::~CHandleManagerEx() {
    assert(entries.size() == free_slots.size());
    for (size_t i = 0; i < entries.size(); ++i) {
        assert(!generations[i]);
        ::operator delete(entries[i]);
    }
}

// No real decoder is linked. Each fake stream produces a finite run of bytes
// so a test can verify the number of reads and the exact boundary of padding.
namespace decoder_fixture {

StreamInfo format = {0, 2, 44100};
int opened;
int closed;
int remaining;
int reads;
int seeks;
int open_result;
double seconds;
double seek_to;
DWORD opener;
HANDLE entered;

void Begin(int length) {
    remaining = length;
    reads = seeks = 0;
    open_result = 0;
    seconds = seek_to = 0;
}

} // namespace decoder_fixture

extern "C" int ov_open_callbacks(void* source, void* state, const char* initial,
                                 long bytes, StreamCallbacks callbacks) {
    using namespace decoder_fixture;
    assert(static_cast<StreamSource*>(source)->decoder == state);
    assert(!initial && bytes == 0);
    assert(!memcmp(&callbacks, &g_StreamCallbacks, sizeof(callbacks)));
    opener = GetCurrentThreadId();
    if (entered)
        SetEvent(entered);
    if (open_result == 0)
        ++opened;
    return open_result;
}

extern "C" StreamInfo* ov_info(void*, int link) {
    assert(link == -1);
    return &decoder_fixture::format;
}

extern "C" long ov_read(void*, char* data, int bytes, int big_endian, int word,
                         int signed_samples, int* section) {
    using namespace decoder_fixture;
    assert(bytes > 0 && bytes <= 4096 && !big_endian && word == 2 && signed_samples);
    ++reads;
    *section = 0;
    int count = remaining < bytes ? remaining : bytes;
    memset(data, 0x5a, count);
    remaining -= count;
    return count;
}

extern "C" double ov_time_tell(void*) {
    return decoder_fixture::seconds;
}

extern "C" int ov_time_seek(void*, double position) {
    using namespace decoder_fixture;
    ++seeks;
    seek_to = position;
    seconds = position;
    return 0;
}

extern "C" int ov_clear(void*) {
    ++decoder_fixture::closed;
    return 0;
}

void BgmBuffer::Sync(BgmBuffer*) {
    assert(!"position synchronization is outside this fixture");
}
