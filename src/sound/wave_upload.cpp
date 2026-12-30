#include <new>
#include "sound/direct_sound.h"
#include "sound/wave.h"

#include <cstring>

bool CDSBuffer::LoadFile(const char* path) {
    if (buffer) {
        buffer->Release();
        buffer = 0;
    }
    CWaveBuffer sample;
    if (!sample.Load(path))
        return false;
    size = sample.size;
    if (!Create(&sample.format, size))
        return false;
    void *first, *second;
    DWORD first_size, second_size;
    if (FAILED(buffer->Lock(0, size, &first, &first_size, &second, &second_size,
                            DSBLOCK_ENTIREBUFFER))) {
        MessageBoxA(0, "バッファのロックに失敗", "DSound-Error", MB_OK);
        return false;
    }
    std::memcpy(first, sample.data, size);
    buffer->Unlock(first, first_size, second, second_size);
    return true;
}
