#include "battle/battle_manager.h"
#include "background/manager.h"
#include "battle/character.h"
#include "battle/effect_manager.h"
#include "battle/hud.h"
#include "battle/match_setup.h"
#include "core/character_id.h"
#include "core/random.h"
#include "core/sound.h"
#include "game/character_manager.h"
#include "game/character_stage.h"
#include "game/match.h"
#include "game/mode.h"
#include "game/story_manager.h"
#include "input/controls.h"
#include "input/progress.h"
#include "replay/replay.h"

void CBattleManagerStory::Load(MatchSetup* match) {
    if (GameMode() == kStoryMode && ReplayMode() == kReplayOff)
        SetReplayMode(kReplayRecord);
    if (ReplayMode() == kReplayPlayback)
        CurrentReplay()->RestoreRound(0, match);

    info = static_cast<CInfoManagerStory*>(g_InfoManager);
    if (g_StoryManager) {
        g_StoryManager->Initialize(match->players[0].character, PlayerInput(0), match->difficulty);
        g_StoryManager->PrepareOpponent(&match->players[1]);
    }

    if (ReplayMode() == kReplayRecord) {
        if (g_StoryManager) {
            signed char count = g_StoryManager->count;
            CurrentReplay()->Initialize(count, GameMode());
        } else
            CurrentReplay()->Initialize(1, GameMode());
        CurrentReplay()->CaptureRound(0, match);
    }

    SeedRandom(match->seed);
    g_Difficulty = match->difficulty;
    g_BackgroundManager->Reset();
    g_CharacterManager->Load(0, &match->players[0], false);
    g_CharacterManager->Load(1, &match->players[1], false);
    InitializePlayers();
    if (g_StoryManager) {
        g_StoryManager->LoadScenario();
    } else {
        if (match->players[0].character == kRemilia)
            match->stage = 16;
        else
            match->stage = CharacterStage(match->players[1].character);
        match->music = CharacterTrack(match->players[1].character);
        ChangeStage(match->stage, 0);
        char path[MAX_PATH];
        wsprintfA(path, "data/bgm/st%02d.ogg", match->music);
        PlayStageTrack(path);
        SetPhase(kRoundStart);
    }
    GetGameProgress()->ClearRewards();
    remaining_continues = 3;
    continued = false;
    players[0]->round_score = 3;
    g_Camera.Update();
}

void CBattleManagerStory::StartOpponent() {
    if (ReplayMode() == kReplayPlayback) {
        signed char sequence = g_StoryManager->sequence;
        CurrentReplay()->RestoreRound(sequence, GetMatchSetup());
    } else if (ReplayMode() == kReplayRecord) {
        signed char sequence = g_StoryManager->sequence;
        CurrentReplay()->CaptureRound(sequence, GetMatchSetup());
    }

    g_EffectManager->Detach(players[1]);
    g_CharacterManager->Release(1);
    g_CharacterManager->Swap(1, CharacterManager::kOpponentReserve);
    players[1] = g_CharacterManager->Get(1);
    if (!g_CharacterManager->IsActive(1)) {
        players[1]->ReplaceOpponent(players[0]);
        players[1]->ResetRound();
        g_CharacterManager->Activate(1);
    }
    players[0]->ReplaceOpponent(players[1]);
    g_Camera.BindFighters(&players[0]->position.x, &players[0]->position.y,
                          &players[1]->position.x, &players[1]->position.y);
    phase_frame = 0;
    fight_ready = 0;
    players[0]->hp = players[0]->max_hp;
    info->ReplaceOpponent();
    g_StoryManager->LoadScenario();
    SetPhase(kIntro);
}

void CBattleManagerStory::RestartAfterContinue() {
    SetReplayMode(kReplayOff);
    players[0]->ResetRound();
    players[1]->ResetRound();
    g_Camera.Update();
    g_Camera.Snap();
    g_StoryManager->RestartScenario();
    g_EffectManager->ClearObjects();
    ResetOverlap();
    outcome = 0;
    g_BattleFrame = 0;
    phase_frame = 0;
    fight_ready = 0;
    GetGameProgress()->ClearRewards();
    memset(g_GroundHeight, 0, sizeof(g_GroundHeight));
    info->Initialize();
    players[0]->round_score = 3;
    if (g_StoryManager->SeekLabel("Continue")) {
        while (g_StoryManager->Update()) {}
    }
    SetPhase(kRoundStart);
}
