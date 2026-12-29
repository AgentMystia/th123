#include "input/progress.h"

#include "game/mode.h"

void GameProgress::MarkCharacterSeen(int id) {
    if (ReplayMode() != kReplayPlayback && !CurrentNetwork() && id < kPlayableCharacters) {
        seen[id] = true;
    }
}
