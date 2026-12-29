#include "game/versus.h"
#include "battle/character.h"
#include "battle/practice.h"
#include "core/sound.h"
#include "game/match.h"
#include "game/mode.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/menu_battle.h"
#include "input/menu_practice.h"
#include "replay/replay.h"

void CBattleManager::UpdateInputs() {
    if (ReplayMode() == kReplayPlayback)
        CurrentReplay()->PlayFrame();

    // Manual practice playback replaces the second controller before either
    // fighter samples its input. The two high bits also drive card shortcuts.
    if (GameMode() == kPracticeMode && g_PracticeSettings->stance == PracticeSettings::kManual &&
        g_PracticeSettings->recording_mode == PracticeSettings::kPlayback && players[1]->input_device &&
        !g_PracticeSettings->recording.empty()) {
        if (g_PracticeSettings->recording_frame >= g_PracticeSettings->recording.size())
            g_PracticeSettings->recording_frame = 0;
        unsigned short word = g_PracticeSettings->recording[g_PracticeSettings->recording_frame];
        CInputManagerEx* manager = players[1]->input_device->manager;
        manager->input = word;
        SetKeyHeld(DIK_F2, (word & 0x4000) > 0);
        SetKeyHeld(DIK_F3, (word & 0x2000) > 0);
        ++g_PracticeSettings->recording_frame;
    }

    players[0]->UpdateInput();
    players[1]->UpdateInput();
    // Only a fresh press of the pause button opens a menu.
    if (!CurrentNetwork() && ReplayMode() != kReplayPlayback) {
        for (int i = 0; i < 2; ++i) {
            if (players[i]->input_device && players[i]->input_device->manager->held.buttons[6] == 1) {
                PlaySystemSound(kMenuCancel);
                if (GameMode() == kPracticeMode)
                    OpenMenu(new CMenuPractice(this));
                else
                    OpenMenu(new CMenuBattle(this));
            }
        }
    }

    g_PracticeSettings->HandleShortcuts();
    if (ReplayMode() == kReplayRecord)
        CurrentReplay()->RecordFrame();

    if (GameMode() == kPracticeMode && g_PracticeSettings->stance == PracticeSettings::kManual &&
        g_PracticeSettings->recording_mode == PracticeSettings::kRecord && players[1]->input_device) {
        unsigned short keys = (KeyPressed(DIK_F2) * 0x4000) | (KeyPressed(DIK_F3) * 0x2000);
        g_PracticeSettings->recording.push_back(players[1]->input_device->manager->output | keys);
    }
}
