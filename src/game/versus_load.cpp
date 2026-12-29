#include "game/versus.h"
#include "background/manager.h"
#include "battle/match_setup.h"
#include "core/random.h"
#include "game/character_manager.h"
#include "game/mode.h"
#include "input/controls.h"
#include "input/progress.h"
#include "replay/replay.h"
#include "sound/track.h"

void CBattleManager::Load(MatchSetup* match) {
    if (ReplayMode() == kReplayPlayback) {
        CurrentReplay()->RestoreRound(0, match);
    } else if (ReplayMode() == kReplayRecord) {
        CurrentReplay()->Initialize(1, GameMode());
        CurrentReplay()->CaptureRound(0, match);
    }
    g_Difficulty = match->difficulty;
    SeedRandom(match->seed);
    g_BackgroundManager->Reset();
    ChangeStage(match->stage, 0);
    char path[MAX_PATH];
    wsprintfA(path, "data/bgm/st%02d.ogg", match->music);
    CueStageTrack(path);
    g_CharacterManager->Load(0, &match->players[0], false);
    g_CharacterManager->Load(1, &match->players[1], false);
    InitializePlayers();
    round_index = 0;
    GetGameProgress()->ClearRewards();
    int count = static_cast<signed char>(RandomRange(3)) + 2;
    for (int i = 0; i < count; ++i)
        GetGameProgress()->QueueRandomReward();
    results.Initialize(MenuInput());
}
