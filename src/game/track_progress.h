#pragma once

#include "core/resource_key.h"
#include "game/mode.h"
#include "input/progress.h"

#include <cstring>

static __forceinline void RegisterTrack(GameProgress& progress, const char* path) {
    if (ReplayMode() != kReplayPlayback && !CurrentNetwork())
        progress.heard_tracks.insert(ResourceKey(path, std::strlen(path)));
}
