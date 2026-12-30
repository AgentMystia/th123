// VC8 needs the array delete declaration before the Win32 headers.
#include <new>
#include "sound/wave.h"

#include "framework/asset_mode.h"
#include "io/resource_reader.h"
#include "sound/direct_sound.h"

#include <cstring>

// Read the fixed chunk order used by the original effects. Input must be
// a valid game resource with a format block that fits in WAVEFORMATEX.
bool ReadWave(const char* path, char** data, DWORD* size, WAVEFORMATEX* format) {
    // Refer to the output slot through the parameter itself. This keeps
    // VC8's stack argument for data and its register argument for size.
    char** const& buffer = data;
    ResourceReader file;
    if (!file.Open(path))
        return false;
    DWORD riff, riff_size, wave, fmt, format_size, samples;
    file.reader->Read(&riff, 4);
    if (riff != mmioFOURCC('R','I','F','F'))
        return false;
    file.reader->Read(&riff_size, 4);
    file.reader->Read(&wave, 4);
    if (wave != mmioFOURCC('W','A','V','E'))
        return false;
    file.reader->Read(&fmt, 4);
    if (fmt != mmioFOURCC('f','m','t',' '))
        return false;
    file.reader->Read(&format_size, 4);
    file.reader->Read(format, format_size);
    file.reader->Read(&samples, 4);
    if (samples != mmioFOURCC('d','a','t','a'))
        return false;
    file.reader->Read(size, 4);
    if (!*size)
        return false;
    if (*buffer)
        delete[] *buffer;
    *buffer = new char[*size];
    file.reader->Read(*buffer, *size);
    return true;
}

bool __fastcall CWaveBuffer::Load(const char* path) {
    if (g_AssetMode.use_converted) {
        // Resource names contain a four-byte extension, including the dot.
        char file[MAX_PATH];
        size_t length = std::strlen(path);
#ifndef TH123_MATCH_RETAIL_LAYOUT
        if (length < 4 || length >= sizeof(file))
            return false;
#endif
        strcpy_s(file, MAX_PATH, path);
        std::memcpy(file + length - 4, ".cv3", 4);
        return LoadSample(file);
    }
    return ReadWave(path, &data, &size, &format);
}

bool __stdcall CWaveBuffer::LoadSample(const char* path) {
    ResourceReader file;
    if (!file.Open(path))
        return false;
    file.reader->Read(&format, sizeof(format));
    file.reader->Read(&size, sizeof(size));
    if (size) {
        if (data) {
            delete[] data;
            data = 0;
        }
        data = new char[size];
        file.reader->Read(data, size);
    }
    return true;
}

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
