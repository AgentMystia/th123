#include "input/progress.h"
#include "core/resource_key.h"
#include <cstring>

bool GameProgress::HasHeardTrack(const char* path) {
    unsigned key = ResourceKey(path, std::strlen(path));
    return heard_tracks.find(key) != heard_tracks.end();
}
