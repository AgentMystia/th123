// Register sound device cleanup after graphics and before the timer starts.
#pragma init_seg(".CRT$XCW")

#include "sound/direct_sound.h"

// Shutdown may follow a partial initialization or an earlier release.
class SoundDeviceLifetime {
public:
    ~SoundDeviceLifetime() { ReleaseSoundDevice(); }
};

SoundDeviceLifetime g_SoundDeviceLifetime;
