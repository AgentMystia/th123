#pragma once

#include "layout.h"

#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>

extern IDirectSound8* g_SoundDevice;
extern IDirectSoundBuffer* g_Primary;
extern IDirectSound3DListener8* g_Listener;

void ReleaseSoundDevice();
HRESULT __stdcall CreateSoundBuffer(DSBUFFERDESC* desc, IDirectSoundBuffer8** buffer);

// Convert a positive gain to hundredths of a decibel.
LONG __stdcall VolumeLevel(float volume);

class CDSBuffer {
public:
    CDSBuffer();
    virtual bool Create(WAVEFORMATEX* format, DWORD bytes);
    virtual ~CDSBuffer();

    bool LoadFile(const char* path);
    bool Load(const void* data, DWORD bytes, WAVEFORMATEX* format);
    void Clear();

    DWORD Position() {
        DWORD playing = ~0u, writing = ~0u;
        if (buffer)
            IDirectSoundBuffer8_GetCurrentPosition(buffer, &playing, &writing);
        return playing;
    }

    void SetPosition(DWORD offset) {
        if (buffer)
            IDirectSoundBuffer8_SetCurrentPosition(buffer, offset);
    }

    void Rewind() {
        if (buffer)
            IDirectSoundBuffer8_SetCurrentPosition(buffer, 0);
    }

    __forceinline void PlayLooping() {
        if (buffer)
            IDirectSoundBuffer8_Play(buffer, 0, 0, DSBPLAY_LOOPING);
    }

    HRESULT Stop() {
        if (buffer) {
            DWORD status;
            IDirectSoundBuffer8_GetStatus(buffer, &status);
            if (status & DSBSTATUS_PLAYING)
                return IDirectSoundBuffer8_Stop(buffer);
        }
        return S_OK;
    }

    void SetVolume(LONG level) {
        if (buffer) {
            IDirectSoundBuffer8_SetVolume(buffer, level);
        }
    }

    IDirectSoundBuffer8* buffer;
    DWORD size;
};

class CDS3DBuffer : public CDSBuffer {
public:
    CDS3DBuffer();
    virtual bool Create(WAVEFORMATEX* format, DWORD bytes);
    virtual ~CDS3DBuffer();

    IDirectSound3DBuffer8* spatial;
};

TH123_SIZE(CDSBuffer, 0xc);
TH123_SIZE(CDS3DBuffer, 0x10);
