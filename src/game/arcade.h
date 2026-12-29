#pragma once

#include "core/character_id.h"
#include "game/versus.h"

#include <list>

class CBattleManagerArcade : public CBattleManager {
public:
    virtual void Load(MatchSetup* match);
    virtual void ScoreRound();
    virtual void SetPhase(int next);
    virtual int UpdateResults();

    void ChooseStage(MatchSetup* match);
    void PrepareOpponent();
    void StartOpponent();

    std::list<CharacterId> remaining;
    int match_number;
    bool waiting;
    int rewards;
};

TH123_SIZE(CBattleManagerArcade, 0x920);
TH123_OFFSET(CBattleManagerArcade, remaining, 0x908);
TH123_OFFSET(CBattleManagerArcade, match_number, 0x914);
TH123_OFFSET(CBattleManagerArcade, waiting, 0x918);
TH123_OFFSET(CBattleManagerArcade, rewards, 0x91c);
