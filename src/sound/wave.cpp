// VC8 needs the array delete declaration before the Win32 headers.
#include <new>
#include "sound/wave.h"

#include "framework/asset_mode.h"
#include "io/resource_reader.h"

#include <cstring>

// Read the fixed chunk order used by the original effects. Input must be
// a valid game resource with a format block that fits in WAVEFORMATEX.
bool ReadWave(const char* path, char** data, DWORD* size, WAVEFORMATEX* format) {
    // Refer to the output slot through the parameter itself. This keeps
    // VC8's stack argument for data and its register argument for size.
    char** const& buffer = data;
    ScopedResource file;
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
    char* const previous = *buffer;
    if (previous)
        delete[] previous;
    *buffer = new char[*size];
    const DWORD bytes = *size;
    file.reader->Read(*buffer, bytes);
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
    char*& previous = data;
    ScopedResource file;
    if (!file.Open(path))
        return false;
    file.reader->Read(&format, sizeof(format));
    file.reader->Read(&size, sizeof(size));
    if (size) {
        if (previous) {
            delete[] previous;
            previous = 0;
        }
        data = new char[size];
        const DWORD bytes = size;
        file.reader->Read(data, bytes);
    }
    return true;
}
