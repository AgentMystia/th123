#include "core/vc8_new.h"
#include "sound/track_state.h"
#include "sound/direct_sound.h"

std::string g_TrackPath;
ResourceHandle g_CurrentTrack;

IDirectSoundBuffer* g_Primary;
IDirectSound8* g_SoundDevice;
IDirectSound3DListener8* g_Listener;
