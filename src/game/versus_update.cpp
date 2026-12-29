#include "game/versus.h"
#include "core/sound.h"
#include "game/match.h"
#include "game/mode.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/menu_battle.h"
#include "input/menu_practice.h"
#include "replay/replay.h"

int CBattleManager::Update() {
    int steps = 1;
    if (HasVisibleMenu())
        return outcome;
    if (CurrentNetwork()) {
        if (KeyPressed(DIK_ESCAPE)) {
            PlaySystemSound(kMenuCancel);
            return 1;
        }
    } else if (KeyPressed(DIK_ESCAPE)) {
        PlaySystemSound(kMenuCancel);
        if (ReplayMode() == kReplayPlayback)
            return 2;
        if (GameMode() == kPracticeMode)
            OpenMenu(new CMenuPractice(this));
        else
            OpenMenu(new CMenuBattle(this));
        return 0;
    }

    if (ReplayMode() == kReplayPlayback) {
        // The last held speed control wins, even over the pause button.
        if (MenuInput()->held.buttons[0])
            steps = 0;
        if (CurrentReplay()->Finished() || KeyPressed(DIK_ESCAPE) ||
            MenuInput()->held.buttons[1] == 1)
            return 2;
        if (MenuInput()->held.buttons[2])
            steps = 2;
        if (MenuInput()->held.buttons[3])
            steps = 4;
        if (MenuInput()->held.buttons[4])
            steps = 8;
        if (MenuInput()->held.buttons[5])
            steps = 16;
    }

    // A fast-forward step can change the phase before the next iteration.
    for (int i = 0; i < steps; ++i) {
        ++phase_frame;
        int status = 0;
        switch (phase) {
        case kIntro:      status = UpdateIntro();      break;
        case kRoundStart: status = UpdateRoundStart(); break;
        case kFight:      status = UpdateFight();      break;
        case kRoundEnd:   status = UpdateRoundEnd();   break;
        case kMatchEnd:   status = UpdateMatchEnd();   break;
        case kResults:    status = UpdateResults();    break;
        case kExit:       status = UpdateExit();       break;
        }
        if (status)
            return status;
    }
    return 0;
}
