#include "battle/battle_manager.h"
#include "battle/character.h"
#include "battle/hud.h"
#include "game/match.h"
#include "game/mode.h"
#include "game/poll_interval.h"
#include "game/save_replay.h"
#include "game/scene.h"
#include "game/story_manager.h"
#include "input/menu_result.h"
#include "input/progress.h"
#include "io/game_config.h"

int CBattleManagerStory::UpdateMatchEnd() {
    if (phase_frame > 180 || !(phase_frame & 3) || players[1]->knocked_out == kTimeout) {
        UpdateInputs();
        if (phase_frame >= 180)
            ClearInputs();
        UpdateCharacters();
        ResolveAttacks();
        ResolvePush();
        AdvanceCharacters();
    }
    FinishFrame();
    if (phase_frame <= 300)
        return 0;
    if (ReplayMode() == kReplayPlayback &&
        (!g_StoryManager || players[0]->hold_down ||
         g_StoryManager->sequence >= g_StoryManager->count))
        return 2;
    if (GameMode() == kScenarioMode) {
        if (!GetGameConfig()->replay_save_mode || GetGameConfig()->replay_save_mode == 1) {
            SaveCurrentReplay();
        } else if (GetGameConfig()->replay_save_mode == 4) {
            GetGameProgress()->ClearRewards();
            OpenMenu(new CMenuEnd(this));
            return 0;
        }
        return 2;
    }
    SetPhase(kResults);
    return 0;
}

int CBattleManagerStory::UpdateResults() {
    ClearInputs();
    if (info->slide_time < 30)
        ++info->slide_time;
    if (g_StoryManager->Update() <= 0) {
        if (players[0]->hold_down && players[0]->knocked_out != kTimeout) {
            SetPhase(kExit);
            return 0;
        }
        if (g_StoryManager->sequence >= g_StoryManager->count)
            return 3;
        PollInterval interval(16);
        while (PendingScene())
            interval.Wait();
        StartOpponent();
    }
    UpdateCharacters();
    ResolvePush();
    AdvanceCharacters();
    FinishFrame();
    return 0;
}
