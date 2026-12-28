#include "input/progress.h"

#include "game/mode.h"

void GameProgress::MarkCharacterSeen(int id) {
    if (ReplayMode() != 2 && !CurrentNetwork() && id < kPlayableCharacters) {
        seen[id] = true;
    }
}
