#include "game/versus.h"
#include "battle/character.h"
#include "battle/info_manager.h"
#include "core/random.h"
#include "game/match.h"
#include "game/mode.h"

void CBattleManager::KnockOut(Character* player) {
    if (GameMode() != kPracticeMode)
        player->knocked_out = true;
}

void CBattleManager::ScoreRound() {
    if (players[0]->knocked_out) {
        if (players[1]->knocked_out) {
            ++players[0]->round_score;
            ++players[1]->round_score;
            round_index = 2;
            // A tied double knockout always leaves the match at 1-1.
            if (players[0]->round_score == players[1]->round_score) {
                players[0]->round_score = players[1]->round_score = 1;
                SetPhase(kRoundEnd);
            } else {
                if (players[0]->round_score == 2)
                    players[1]->hold_down = true;
                else
                    players[0]->hold_down = true;
                SetPhase(kMatchEnd);
            }
        } else {
            ++players[1]->round_score;
            if (players[1]->round_score == 2) {
                players[0]->hold_down = true;
                round_index = 2;
                SetPhase(kMatchEnd);
            } else {
                ++round_index;
                SetPhase(kRoundEnd);
            }
        }
    } else if (players[1]->knocked_out) {
        ++players[0]->round_score;
        if (players[0]->round_score == 2) {
            players[1]->hold_down = true;
            round_index = 2;
            SetPhase(kMatchEnd);
        } else {
            ++round_index;
            SetPhase(kRoundEnd);
        }
    }
}

void CBattleManager::AdvanceFrame() {
    // The gauge fills every frame before a weather begins. Once active it
    // drains on odd frames only, using the frame index before the base tick.
    if (phase == kFight) {
        if (g_WeatherId != Character::kNoWeather) {
            g_WeatherTimer -= g_BattleFrame & 1;
            if (g_WeatherTimer <= 0) {
                g_WeatherTimer = 0;
                ActivateWeather(Character::kNoWeather, true);
            }
        } else {
            ++g_WeatherTimer;
            if (g_ForecastId == Character::kNoWeather && g_WeatherTimer >= 0) {
                SetForecast(RandomRange(20));
            } else if (g_WeatherTimer >= 999) {
                g_WeatherTimer = 999;
                ActivateWeather(g_ForecastId, true);
                // Random weather resolves during activation. Shorten the
                // duration according to the resolved ID, keeping VC8's
                // separate switch arms and truncation of the fractional part.
                switch (g_WeatherId) {
                case 8: g_WeatherTimer *= 0.75; break;
                case 13: g_WeatherTimer *= 0.75; break;
                case 5: g_WeatherTimer *= 0.5; break;
                case 10: g_WeatherTimer *= 0.5; break;
                case 12: g_WeatherTimer *= 0.75; break;
                }
            }
        }
    }
    CBattleManagerBase::AdvanceFrame();
}
