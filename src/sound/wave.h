#pragma once

#include "layout.h"

#include <windows.h>
#include <mmsystem.h>

class CWaveBuffer {
public:
    CWaveBuffer() : data(0), size(0) {}
    ~CWaveBuffer() {
        if (data)
            delete[] data;
    }

    bool __fastcall Load(const char* path);
    bool __stdcall LoadSample(const char* path);

    WAVEFORMATEX format;
    char* data;
    DWORD size;

private:
    CWaveBuffer(const CWaveBuffer&);
    CWaveBuffer& operator=(const CWaveBuffer&);
};

TH123_SIZE(CWaveBuffer, 0x1c);
TH123_OFFSET(CWaveBuffer, data, 0x14);
TH123_OFFSET(CWaveBuffer, size, 0x18);
