#pragma once

#include "sound/manager.h"
#include "sound/stream.h"

// The framework test links the global managers but never opens a device.
// The sound test exercises the channel and stream implementations.
CDSBuffer::CDSBuffer() : buffer(0), size(0) {}
CDSBuffer::~CDSBuffer() { assert(!buffer); }
bool CDSBuffer::Create(WAVEFORMATEX*, DWORD) { assert(false); return false; }

CDS3DBuffer::CDS3DBuffer() : spatial(0) {}
CDS3DBuffer::~CDS3DBuffer() { assert(!spatial); }
bool CDS3DBuffer::Create(WAVEFORMATEX*, DWORD) { assert(false); return false; }

template<> CHandleManagerEx<BgmBuffer>::~CHandleManagerEx() {
    assert(entries.empty() && generations.empty() && free_slots.empty());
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
    assert(!g_Streams.buffers.generation && g_Streams.buffers.entries.empty());
    assert(g_Streams.pending.empty() && g_Streams.active.empty() && g_Streams.retired.empty());
}
