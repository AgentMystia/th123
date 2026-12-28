#include "game/track_progress.h"

void GameProgress::MarkTrackHeard(const char* path) {
    RegisterTrack(*this, path);
}
