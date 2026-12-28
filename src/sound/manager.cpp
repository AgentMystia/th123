#include "sound/manager.h"
#include "core/sound.h"

static const float kSilenceThreshold = 0.002f;

void SoundManager::Play(ResourceHandle id) {
    if (id) {
        CDSBuffer* effect = *effects.Lookup(id);
        if (effect->buffer) {
            DWORD status;
            effect->buffer->GetStatus(&status);
            if (status & DSBSTATUS_PLAYING) {
                effect->buffer->Stop();
            }
            if (effect->buffer) {
                effect->buffer->SetCurrentPosition(0);
            }
            if (effect->buffer) {
                effect->buffer->Play(0, 0, 0);
            }
        }
    }
}

void PlaySystemSound(unsigned int id) {
    if (id <= 127) {
        g_SoundManager.Play(g_SystemSounds[id]);
    }
}

void SoundManager::SetVolume(ResourceHandle id, float volume) {
    if (id) {
        float combined = master * volume;
        __declspec(align(8)) LONG level =
            combined <= kSilenceThreshold ? DSBVOLUME_MIN : VolumeLevel(combined);
        (*effects.Lookup(id))->SetVolume(level);
    }
}

void SoundManager::SetVolume(float volume) {
    const __declspec(align(8)) float requested = volume;
    if (requested < 0.0f) {
        master = 0.0f;
    } else if (requested > 1.0f) {
        master = 1.0f;
    } else {
        master = requested;
    }

    float combined = gain * master;
    LONG level = combined <= kSilenceThreshold ? DSBVOLUME_MIN : VolumeLevel(combined);
    for (int i = 0; i < 32; ++i) {
        channels[i].SetVolume(level);
        spatial_channels[i].SetVolume(level);
    }
}
