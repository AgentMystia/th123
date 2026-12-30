#include "sound/direct_sound.h"

// Shutdown may follow a partial initialization or an earlier release.
class SoundDeviceLifetime {
public:
    ~SoundDeviceLifetime() { ReleaseSoundDevice(); }
};

SoundDeviceLifetime g_SoundDeviceLifetime;
