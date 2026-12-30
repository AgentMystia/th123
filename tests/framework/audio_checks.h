#pragma once

#include "sound/manager.h"
#include "sound/stream.h"

static ULONG WINAPI ReleaseSound(IDirectSound8* sound) {
    assert(sound == g_SoundDevice && ++shutdown_step == 4);
    return 0;
}

static void CheckAudioState() {
    assert(!g_SoundManager.waves.generation && !g_SoundManager.effects.generation);
    assert(g_SoundManager.waves.storage.empty() && g_SoundManager.effects.storage.empty());
    for (int i = 0; i < 32; ++i) {
        assert(!g_SoundManager.channels[i].buffer);
        assert(!g_SoundManager.spatial_channels[i].buffer);
        assert(!g_SoundManager.spatial_channels[i].spatial);
    }
    assert(!g_Streams.tick && !g_Streams.wake && !g_Streams.running);
    assert(!g_Streams.updater.handle && !g_Streams.loader.handle);
    assert(g_Streams.buffers.generations.empty() && g_Streams.buffers.free_slots.empty());
    assert(!g_Streams.buffers.generation && g_Streams.buffers.entries.empty());
    assert(g_Streams.pending.empty() && g_Streams.active.empty() && g_Streams.retired.empty());
}
