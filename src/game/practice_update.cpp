#include "battle/practice.h"
#include "battle/battle_manager.h"
#include "battle/character.h"
#include "battle/info_manager.h"
#include "game/match.h"
#include "game/mode.h"
#include "input/controls.h"
#include "input/profile.h"

void PracticeSettings::Update() {
    Character* players[2] = { g_BattleManager->players[0], g_BattleManager->players[1] };
    if (GameMode() == kPracticeMode) {
        // VC8 merges the enabled styles after counting their separate writes.
        switch (guard_style) {
        case kAuto:
            guard = 1;
            break;
        case kOff:
            guard = 0;
            break;
        case kStanding:
            guard = 1;
            break;
        case kCrouching:
            guard = 1;
            break;
        case kAfterHit:
            if (players[1]->IsGuarding()) {
                guard = 0;
            } else if (players[1]->IsHit()) {
                guard = 1;
            } else if (players[0]->IsBasicAction() && players[1]->IsBasicAction()) {
                guard = 0;
            }
            break;
        }

        if (players[0]->IsBasicAction()) {
            players[0]->hp = players[0]->max_hp;
            players[0]->spirit = players[0]->max_spirit = Character::kFullSpirit;
            players[0]->recharge_delay = 0;
            players[0]->rebuild_progress = 0;
        }
        if (players[1]->IsBasicAction()) {
            const int hp = players[1]->max_hp - health * Character::kFullHealth / 10;
            players[1]->hp = max(1, hp);
            if (g_PracticeSettings->spirit_level <= 5) {
                const int limit = g_PracticeSettings->spirit_level * Character::kFullSpirit / 5;
                players[1]->spirit = min(players[1]->spirit, limit);
                players[1]->max_spirit =
                    g_PracticeSettings->spirit_level * Character::kFullSpirit / 5;
            } else {
                // The unlimited setting restores player one's spirit in retail.
                players[0]->spirit = players[0]->max_spirit = Character::kFullSpirit;
                players[0]->recharge_delay = 0;
            }
            players[1]->rebuild_progress = 0;
        }

        int selected;
        if (weather) {
            selected = weather - 1;
            g_WeatherTimer = 999;
        } else {
            selected = Character::kNoWeather;
            g_WeatherTimer = 0;
        }
        if (selected != g_WeatherId) {
            ActivateWeather(selected, true);
        }

        if (stance == kManual) {
            if (!players[1]->input_device) {
                AssignDevice(1, true);
                if (PlayerInput(1)) {
                    Profile(1)->SelectDevice(PlayerDevice(1));
                    players[1]->input_device = &Profile(1)->controller;
                }
            }
        } else {
            players[1]->input_device = NULL;
        }
    } else {
        if (freeze_weather) {
            g_WeatherTimer = 999;
        }
        if (health == 1) {
            for (int i = 0; i < 2; ++i) {
                if (!players[i]->IsHit()) {
                    players[i]->hp = players[i]->max_hp;
                }
                if (players[i]->IsBasicAction()) {
                    players[i]->spirit = players[i]->max_spirit = Character::kFullSpirit;
                    players[i]->recharge_delay = 0;
                    players[i]->rebuild_progress = 0;
                }
            }
        }
    }
}
