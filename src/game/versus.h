#pragma once

#include "battle/battle_manager.h"
#include "game/scenario.h"

class CBattleManager : public CBattleManagerBase {
public:
    CBattleManager();
    virtual void Load(MatchSetup* match);
    virtual void Reset();
    virtual int Update();
    virtual int UpdateIntro();
    virtual int UpdateRoundStart();
    virtual int UpdateFight();
    virtual int UpdateRoundEnd();
    virtual int UpdateMatchEnd();
    virtual int UpdateResults();
    virtual int UpdateExit();
    virtual void KnockOut(Character* player);
    virtual void ScoreRound();
    virtual void SetPhase(int next);
    virtual void Draw();
    virtual void AdvanceFrame();
    virtual void UpdateInputs();

    // ScoreRound has marked the defeated player with hold_down.
    void PrepareResults();

    CScenarioData results;
    signed char round_index;
};

TH123_SIZE(CBattleManager, 0x908);
TH123_OFFSET(CBattleManager, results, 0x8c);
TH123_OFFSET(CBattleManager, round_index, 0x904);
