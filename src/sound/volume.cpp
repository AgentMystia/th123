#include "sound/direct_sound.h"
#include "sound/manager.h"
#include "sound/settings.h"

#include <math.h>

LONG __stdcall VolumeLevel(float volume) {
    const __declspec(align(64)) float input = volume;
    float level = static_cast<float>(log10(input));
    LONG result = static_cast<LONG>(33.22f * 100.0f * level);
    if (result < DSBVOLUME_MIN) {
        return DSBVOLUME_MIN;
    }
    return result > DSBVOLUME_MAX ? DSBVOLUME_MAX : result;
}

void SetSoundVolume(int percent) {
    g_SoundManager.SetVolume(MasterVolume(percent));
    for (int i = 0; i < 128; ++i) {
        g_SoundManager.SetVolume(g_SystemSounds[i], 1.0f);
    }
}
