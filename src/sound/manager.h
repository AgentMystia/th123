#pragma once

#include "core/handle_manager.h"
#include "sound/direct_sound.h"

class CWaveBuffer;

class SoundManager {
public:
    bool Initialize();
    void Shutdown();

    ResourceHandle Load(const char* path);
    // Nonzero handles must refer to a loaded effect.
    void Play(ResourceHandle id);
    bool Release(ResourceHandle id);
    void SetVolume(float volume);
    void SetVolume(ResourceHandle id, float volume);

    CHandleManager<CWaveBuffer*> waves;
    CHandleManager<CDSBuffer*> effects;
    CDSBuffer channels[32];
    CDS3DBuffer spatial_channels[32];
    int next_channel;
    int next_spatial_channel;
    float master;
    float gain;
};

TH123_OFFSET(SoundManager, channels, 0xc8);
TH123_OFFSET(SoundManager, spatial_channels, 0x248);
TH123_OFFSET(SoundManager, master, 0x450);
extern SoundManager g_SoundManager;
extern ResourceHandle g_SystemSounds[128];
