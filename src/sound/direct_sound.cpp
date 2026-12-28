#include "sound/direct_sound.h"
#include "sound/manager.h"

#include <cstring>

template<class T>
static void ReleaseSoundInterface(T*& value) {
    if (value) {
        value->Release();
        value = 0;
    }
}

CDSBuffer::CDSBuffer() : buffer(0), size(0) {}

CDSBuffer::~CDSBuffer() {
    if (buffer) {
        buffer->Release();
        buffer = 0;
    }
}

bool CDSBuffer::Create(WAVEFORMATEX* format, DWORD bytes) {
    DSBUFFERDESC desc = {};
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_GLOBALFOCUS | DSBCAPS_CTRLVOLUME |
                   DSBCAPS_LOCSOFTWARE;
    desc.dwBufferBytes = bytes;
    desc.lpwfxFormat = format;
    if (FAILED(CreateSoundBuffer(&desc, &buffer))) {
        MessageBoxA(0, "DirectSoundBuffer8の取得に失敗", "DSound-Error", MB_OK);
        return false;
    }
    return true;
}

CDS3DBuffer::CDS3DBuffer() {
    buffer = 0;
    spatial = 0;
}

CDS3DBuffer::~CDS3DBuffer() {
    if (spatial) {
        spatial->Release();
        spatial = 0;
    }
    if (buffer) {
        buffer->Release();
        buffer = 0;
    }
}

bool CDS3DBuffer::Create(WAVEFORMATEX* format, DWORD bytes) {
    DSBUFFERDESC desc = {};
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DSBCAPS_LOCDEFER | DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_GLOBALFOCUS |
                   DSBCAPS_CTRLVOLUME | DSBCAPS_CTRL3D;
    desc.dwBufferBytes = bytes;
    desc.lpwfxFormat = format;
    if (FAILED(CreateSoundBuffer(&desc, &buffer))) {
        MessageBoxA(0, "DirectSoundBuffer8の取得に失敗", "DSound-Error", MB_OK);
        return false;
    }
    if (FAILED(buffer->QueryInterface(IID_IDirectSound3DBuffer8,
                                      reinterpret_cast<void**>(&spatial)))) {
        MessageBoxA(0, "DirectSound3DBuffer8の取得に失敗", "DSound-Error", MB_OK);
        return false;
    }
    spatial->SetMinDistance(3.0f, DS3D_DEFERRED);
    return true;
}

void ReleaseSoundDevice() {
    ReleaseSoundInterface(g_Listener);
    ReleaseSoundInterface(g_Primary);
    ReleaseSoundInterface(g_SoundDevice);
}

HRESULT __stdcall CreateSoundBuffer(DSBUFFERDESC* desc, IDirectSoundBuffer8** buffer) {
    IDirectSoundBuffer* temporary = 0;
    HRESULT result = g_SoundDevice->CreateSoundBuffer(desc, &temporary, 0);
    if (FAILED(result)) {
        MessageBoxA(0, "テンポラリバッファの生成に失敗", "DSound-Error", MB_OK);
        return result;
    }
    result = temporary->QueryInterface(IID_IDirectSoundBuffer8, reinterpret_cast<void**>(buffer));
    temporary->Release();
    return result;
}

void CDSBuffer::Clear() {
    if (buffer) {
        void* output;
        DWORD bytes;
        buffer->Lock(0, 0, &output, &bytes, 0, 0, DSBLOCK_ENTIREBUFFER);
        // The original passes a zero byte count here. The lock and unlock
        // still take place, but no bytes in the output region are changed.
        std::memset(output, 0, 0);
        buffer->Unlock(output, bytes, 0, 0);
    }
}

bool CDSBuffer::Load(const void* data, DWORD bytes, WAVEFORMATEX* format) {
    if (buffer) {
        buffer->Release();
        buffer = 0;
    }
    if (!Create(format, bytes)) {
        buffer = 0;
        return false;
    }
    if (data) {
        void *first, *second;
        DWORD first_size, second_size;
        if (FAILED(buffer->Lock(0, bytes, &first, &first_size, &second, &second_size,
                                DSBLOCK_ENTIREBUFFER))) {
            MessageBoxA(0, "バッファのロックに失敗", "DSound-Error", MB_OK);
            return false;
        }
        std::memcpy(first, data, first_size);
        std::memcpy(second, static_cast<const char*>(data) + first_size, second_size);
        buffer->Unlock(first, first_size, second, second_size);
    } else {
        Clear();
    }
    size = bytes;
    return true;
}

bool SoundManager::Initialize() {
    // All 64 mixing channels start with the same mono PCM silence.
    char silence[0x40000] = {};
    WAVEFORMATEX format;
    format.cbSize = 0;
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nSamplesPerSec = 44100;
    format.wBitsPerSample = 16;
    format.nChannels = 1;
    format.nBlockAlign = 2;
    format.nAvgBytesPerSec = 88200;
    for (int i = 0; i < 32; ++i) {
        channels[i].Load(silence, sizeof(silence), &format);
        spatial_channels[i].Load(silence, sizeof(silence), &format);
    }
    master = gain = 1.0f;
    next_channel = 0;
    next_spatial_channel = 0;
    return true;
}

void SoundManager::Shutdown() {
    for (int i = 0; i < 32; ++i) {
        ReleaseSoundInterface(channels[i].buffer);
        ReleaseSoundInterface(spatial_channels[i].spatial);
        ReleaseSoundInterface(spatial_channels[i].buffer);
    }
}
