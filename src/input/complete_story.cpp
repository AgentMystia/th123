#include "input/progress.h"
#include "game/mode.h"

void GameProgress::CompleteStory(int character, int difficulty) {
    if (ReplayMode() != 2 && !CurrentNetwork()) {
        cleared_difficulties |= 1 << difficulty;
        story_clears[character] |= 1 << difficulty;
        RefreshUnlocks();
        Save();
    }
}
