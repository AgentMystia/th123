#include "game/versus.h"

#include "battle/character.h"
#include "battle/info_manager.h"
#include "core/sound.h"
#include "game/mode.h"

void CBattleManager::Reset() {
    results.Reset();
}

void CBattleManager::Draw() {
    CBattleManagerBase::Draw();
    if (phase == kResults || phase == kExit)
        results.Draw();
}

int CBattleManager::UpdateIntro() {
    UpdateCharacters();
    ResolvePush();
    AdvanceCharacters();
    FinishFrame();
    if (phase_frame > 60) {
        PlayStageTrack(0);
        SetPhase(kRoundStart);
    }
    return 0;
}

int CBattleManager::UpdateRoundStart() {
    UpdateInputs();
    ClearAttackInputs();
    UpdateCharacters();
    ResolvePush();
    AdvanceCharacters();
    FinishFrame();
    if (fight_ready)
        SetPhase(kFight);
    return 0;
}

int CBattleManager::UpdateFight() {
    UpdateInputs();
    UpdateCharacters();
    ResolveAttacks();
    ResolvePush();
    AdvanceCharacters();
    FinishFrame();
    ScoreRound();
    return 0;
}

int CBattleManager::UpdateRoundEnd() {
    // Slow the character simulation after a knockout. HUD and camera
    // still receive one update on every frame.
    if (phase_frame > 120 || !(phase_frame & 3)) {
        UpdateInputs();
        if (phase_frame > 120)
            ClearAttackInputs();
        UpdateCharacters();
        if (!players[0]->round_ready || !players[1]->round_ready)
            ResolveAttacks();
        ResolvePush();
        AdvanceCharacters();
    }
    FinishFrame();
    if (players[0]->round_ready && players[1]->round_ready)
        SetPhase(kRoundStart);
    return 0;
}

int CBattleManager::UpdateMatchEnd() {
    if (phase_frame > 180 || !(phase_frame & 3)) {
        UpdateInputs();
        if (phase_frame >= 180)
            ClearInputs();
        UpdateCharacters();
        ResolveAttacks();
        ResolvePush();
        AdvanceCharacters();
    }
    FinishFrame();
    if (phase_frame > 360) {
        if (ReplayMode() == kReplayPlayback)
            return 2;
        SetPhase(kResults);
    }
    return 0;
}

int CBattleManager::UpdateResults() {
    UpdateInputs();
    ClearInputs();
    if (g_InfoManager->slide_time < 30)
        ++g_InfoManager->slide_time;
    if (results.Update() <= 0)
        SetPhase(kExit);
    UpdateCharacters();
    ResolvePush();
    AdvanceCharacters();
    FinishFrame();
    return 0;
}

int CBattleManager::UpdateExit() {
    return 1;
}
