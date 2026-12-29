#include "battle/battle_manager.h"
#include "battle/character.h"
#include "battle/practice.h"
#include "core/sound.h"
#include "game/mode.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/menu_battle.h"
#include "replay/replay.h"

void CBattleManagerStory::UpdateInputs() {
    if (ReplayMode() == kReplayPlayback)
        CurrentReplay()->PlayFrame();
    players[0]->UpdateInput();
    players[1]->UpdateInput();
    if (!CurrentNetwork() && ReplayMode() != kReplayPlayback) {
        for (int i = 0; i < 2; ++i) {
            if (players[i]->input_device &&
                players[i]->input_device->manager->held.buttons[6] == 1) {
                PlaySystemSound(kMenuCancel);
                OpenMenu(new CMenuBattle(this));
            }
        }
    }
    g_PracticeSettings->HandleShortcuts();
    if (ReplayMode() == kReplayRecord)
        CurrentReplay()->RecordFrame();
    if (phase != kFight && phase != kRoundEnd) {
        if (phase != kRoundStart)
            ClearAttackInputs();
        else
            ClearInputs();
    }
}

int CBattleManagerStory::Update() {
    int steps = 1;
    if (HasVisibleMenu())
        return outcome;
    if (KeyPressed(DIK_ESCAPE)) {
        if (ReplayMode() == kReplayPlayback)
            return 2;
        PlaySystemSound(kMenuCancel);
        OpenMenu(new CMenuBattle(this));
        return 0;
    }

    if (ReplayMode() == kReplayPlayback) {
        while (true) {
            if (CurrentReplay()->Finished() || MenuInput()->held.buttons[1] == 2)
                return 2;
            if (phase == kIntro) {
                ++phase_frame;
                UpdateIntro();
            } else if (phase == kResults) {
                ++phase_frame;
                UpdateResults();
            } else if (phase == kDialogue) {
                ++phase_frame;
                UpdateDialogue();
            } else {
                break;
            }
        }
        if (MenuInput()->held.buttons[0]) steps = 0;
        if (MenuInput()->held.buttons[2]) steps = 2;
        if (MenuInput()->held.buttons[3]) steps = 4;
        if (MenuInput()->held.buttons[4]) steps = 8;
        if (MenuInput()->held.buttons[5]) steps = 16;
    }

    for (int i = 0; i < steps; ++i) {
        ++phase_frame;
        int status = 0;
        switch (phase) {
        case kIntro:      status = UpdateIntro();      break;
        case kRoundStart: status = UpdateRoundStart(); break;
        case kFight:      status = UpdateFight();      break;
        case kRoundEnd:   status = UpdateRoundEnd();   break;
        case kDialogue:   status = UpdateDialogue();   break;
        case kMatchEnd:   status = UpdateMatchEnd();   break;
        case kResults:    status = UpdateResults();    break;
        case kExit:       status = UpdateExit();       break;
        }
        if (status)
            return status;
    }
    return 0;
}
