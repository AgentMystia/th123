#pragma once

#include "battle/battle_manager.h"

#include <assert.h>

// Scene and menu fixtures implement only the hooks exercised by their tests.
// Any unexpected attempt to run a battle phase should fail immediately.
template <class Manager>
class ManagerStub : public Manager {
public:
    virtual int Update() { assert(false); return 0; }
    virtual int UpdateIntro() { assert(false); return 0; }
    virtual int UpdateRoundStart() { assert(false); return 0; }
    virtual int UpdateFight() { assert(false); return 0; }
    virtual int UpdateRoundEnd() { assert(false); return 0; }
    virtual int UpdateMatchEnd() { assert(false); return 0; }
    virtual int UpdateResults() { assert(false); return 0; }
    virtual int UpdateExit() { assert(false); return 0; }
    virtual void KnockOut(Character*) { assert(false); }
    virtual void ScoreRound() { assert(false); }
    virtual void SetPhase(int) { assert(false); }
    virtual void UpdateInputs() { assert(false); }
};
