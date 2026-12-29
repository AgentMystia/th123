#pragma once

#include "../support/session_fixture.h"
#include "input/controls.h"
#include "input/menu_battle.h"
#include "input/menu_practice.h"
#include "input/menu_result.h"
#include "replay/replay.h"

namespace {

bool visible;
bool escape;
bool pressed[256];
CInputManagerCluster controls;
int menu_type;
CBattleManagerBase* paused_battle;

class DispatchProbe : public CBattleManager {
public:
    int cancel_after;

    int Step(int number) {
        assert(phase == number);
        Trace("step");
        phase = phase == kRoundEnd ? kMatchEnd : phase + 1;
        return --cancel_after == 0 ? 9 : 0;
    }

    virtual int UpdateIntro() { return Step(kIntro); }
    virtual int UpdateRoundStart() { return Step(kRoundStart); }
    virtual int UpdateFight() { return Step(kFight); }
    virtual int UpdateRoundEnd() { return Step(kRoundEnd); }
    virtual int UpdateMatchEnd() { return Step(kMatchEnd); }
    virtual int UpdateResults() { return Step(kResults); }
    virtual int UpdateExit() { return Step(kExit); }
};

void TestDispatch() {
    DispatchProbe battle;
    battle.outcome = 7;
    battle.phase = battle.kIntro;
    battle.phase_frame = 1;
    battle.cancel_after = 7;
    visible = true;
    escape = true;
    assert(battle.Update() == 7 && battle.phase_frame == 1);
    visible = false;
    g_ReplayMode = 0;
    g_GameMode = kPracticeMode;
    assert(!battle.Update() && menu_type == 1 && paused_battle == &battle);
    g_GameMode = kVersusCpuMode;
    assert(!battle.Update() && menu_type == 2 && paused_battle == &battle);
    SessionFixture session;
    g_Network = &session;
    assert(battle.Update() == 1 && capture.sound == kMenuCancel);
    g_Network = 0;
    g_ReplayMode = 2;
    assert(battle.Update() == 2 && battle.phase_frame == 1);
    escape = false;
    Replay& replay = *CurrentReplay();
    replay.rounds.resize(1);
    replay.current = &replay.rounds.front();
    replay.playback_round = replay.last_round = 0;
    assert(battle.Update() == 2 && battle.phase_frame == 1);
    replay.current->inputs.push_back(1);
    controls.held.buttons[1] = 1;
    assert(battle.Update() == 2 && battle.phase_frame == 1);
    controls.held.buttons[1] = 2;
    controls.held.buttons[0] = 1;
    assert(!battle.Update() && battle.phase_frame == 1);
    Expect("");

    controls.held.buttons[2] = 1;
    assert(!battle.Update() && battle.phase_frame == 3);
    Expect("step step");
    controls.held.buttons[3] = 1;
    assert(!battle.Update() && battle.phase_frame == 7);
    Expect("step step step step");
    controls.held.buttons[4] = 1;
    assert(battle.Update() == 9 && battle.phase_frame == 8);
    Expect("step");

    // Phase 4 has no callback. It still advances the local frame counter.
    battle.phase = 4;
    assert(!battle.Update() && battle.phase_frame == 16);
    controls.held.buttons[5] = 1;
    assert(!battle.Update() && battle.phase_frame == 32);
    g_ReplayMode = 0;
    assert(!battle.Update() && battle.phase_frame == 33);
    Expect("");
    replay.current->inputs.clear();
    paused_battle = 0;
}

} // namespace

int g_RequestedMenu;
bool HasVisibleMenu() { return visible; }
bool KeyPressed(unsigned char key, bool shift, bool alt, bool control) {
    assert(!shift && !alt && !control);
    return key == DIK_ESCAPE ? escape : pressed[key];
}
void SetKeyHeld(unsigned char key, unsigned char frames) {
    pressed[key] = frames != 0;
}
CInputManagerCluster* MenuInput() { return &controls; }
void OpenMenu(Menu* menu) { assert(menu); delete menu; }

// The dispatcher owns menu selection. Initialization of the designs and
// subsequent navigation belong to the input module's menu tests.
CMenuPractice::CMenuPractice(CBattleManagerBase* battle) {
    paused_battle = battle;
    menu_type = 1;
}
CMenuPractice::~CMenuPractice() {}
bool CMenuPractice::Update() { assert(false); return false; }
void CMenuPractice::Draw() { assert(false); }
CMenuBattle::CMenuBattle(CBattleManagerBase* battle) {
    paused_battle = battle;
    menu_type = 2;
}
CMenuBattle::~CMenuBattle() {}
bool CMenuBattle::Update() { assert(false); return false; }
void CMenuBattle::Draw() { assert(false); }
CMenuEnd::CMenuEnd(CBattleManagerBase* battle) {
    paused_battle = battle;
    menu_type = 3;
}
CMenuEnd::~CMenuEnd() {}
bool CMenuEnd::Update() { assert(false); return false; }
void CMenuEnd::Draw() { assert(false); }
