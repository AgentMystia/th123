#include "battle/practice.h"
#include "battle/battle_manager.h"
#include "battle/character.h"
#include "battle/info_manager.h"
#include "game/match.h"
#include "game/mode.h"
#include "input/controls.h"
#include "input/direct_input.h"

void PracticeSettings::HandleShortcuts() {
    if (CurrentNetwork())
        return;

    if (GameMode() == kVersusCpuMode || GameMode() == kVersusPlayerMode) {
        if (KeyPressed(DIK_F7)) {
            freeze_weather = 0;
            g_WeatherTimer = 0;
            ActivateWeather(Character::kNoWeather, true);
        }
        if (KeyPressed(DIK_F6)) {
            freeze_weather = 1;
            ActivateWeather((g_WeatherId + 18) % 19, true);
        }
        if (KeyPressed(DIK_F5)) {
            freeze_weather = 1;
            ActivateWeather((g_WeatherId + 1) % 19, true);
        }
        if (KeyPressed(DIK_F1))
            health = (health + 1) % 2;
    }

    if (GameMode() == kPracticeMode) {
        if (KeyPressed(DIK_F1))
            health = (health + 1) % 11;
        if (g_BattleManager->players[1]->input_device) {
            if (KeyPressed(DIK_F7)) {
                recording_mode = kPlayback;
                CInputManagerEx* manager = g_BattleManager->players[1]->input_device->manager;
                manager->playback = true;
                manager->input = 0;
            }
            if (KeyPressed(DIK_F6)) {
                recording_mode = kIdle;
                g_BattleManager->players[1]->input_device->manager->playback = false;
            }
            if (KeyPressed(DIK_F5)) {
                recording_mode = kRecord;
                recording.clear();
                g_BattleManager->players[1]->input_device->manager->playback = false;
            }
        }
    }

    if (GameMode() == kVersusCpuMode || GameMode() == kVersusPlayerMode || GameMode() == kPracticeMode) {
        if (!g_BattleManager->players[0]->IsHit() && !g_BattleManager->players[1]->IsHit()) {
            if (KeyPressed(DIK_F3)) {
                for (int i = 0; i < Character::kHandSize; ++i) {
                    g_BattleManager->players[0]->RemoveTopCard();
                    g_BattleManager->players[1]->RemoveTopCard();
                }
                g_BattleManager->players[0]->deck.Reset(true);
                g_BattleManager->players[1]->deck.Reset(true);
            }
            if (KeyPressed(DIK_F2)) {
                for (int i = 0; i < Character::kHandSize; ++i) {
                    g_BattleManager->players[0]->DrawCard();
                    g_BattleManager->players[1]->DrawCard();
                }
            }
        }
    }
}
