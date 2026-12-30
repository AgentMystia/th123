#pragma once

#include "sound/direct_sound.h"

// Quieter requests skip the logarithm and use the hardware's mute level.
__forceinline LONG BufferVolume(float gain) {
    return gain <= 0.002f ? DSBVOLUME_MIN : VolumeLevel(gain);
}
