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
    HandlePause();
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
    HandlePause();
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
        HandlePause();
        if (phase_frame > 120)
            ClearAttackInputs();
        UpdateCharacters();
        if (!players[0]->flag_577 || !players[1]->flag_577)
            ResolveAttacks();
        ResolvePush();
        AdvanceCharacters();
    }
    FinishFrame();
    if (players[0]->flag_577 && players[1]->flag_577)
        SetPhase(kRoundStart);
    return 0;
}

int CBattleManager::UpdateMatchEnd() {
    if (phase_frame > 180 || !(phase_frame & 3)) {
        HandlePause();
        if (phase_frame >= 180)
            ClearInputs();
        UpdateCharacters();
        ResolveAttacks();
        ResolvePush();
        AdvanceCharacters();
    }
    FinishFrame();
    if (phase_frame > 360) {
        if (ReplayMode() == 2)
            return 2;
        SetPhase(kResults);
    }
    return 0;
}

int CBattleManager::UpdateResults() {
    HandlePause();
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
