#include "input/progress.h"
#include "game/mode.h"

void GameProgress::UnlockStage(int stage) {
    if (ReplayMode() != kReplayPlayback && !CurrentNetwork()) {
        stages.insert(stage);
    }
}

bool GameProgress::HasStage(int stage) {
    return stages.find(stage) != stages.end();
}
