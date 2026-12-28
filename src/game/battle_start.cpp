#include "battle/battle_manager.h"
#include "battle/character.h"
#include "battle/info_manager.h"
#include "battle/practice.h"
#include "battle/weather.h"
#include "game/character_manager.h"

#include <string.h>

void CBattleManagerBase::InitializePlayers() {
    players[0] = g_CharacterManager->Get(0);
    players[1] = g_CharacterManager->Get(1);
    players[0]->ReplaceOpponent(players[1]);
    players[1]->ReplaceOpponent(players[0]);
    players[0]->ResetRound();
    players[1]->ResetRound();
    g_CharacterManager->Activate(0);
    g_CharacterManager->Activate(1);

    g_Camera.Initialize(&players[0]->position.x, &players[0]->position.y,
                        &players[1]->position.x, &players[1]->position.y);
    g_EffectManager->ClearObjects();
    ResetOverlap();
    outcome = 0;
    g_BattleFrame = 0;
    phase_frame = 0;
    fight_ready = 0;
    memset(g_GroundHeight, 0, sizeof(g_GroundHeight));
    g_InfoManager->Initialize();
    g_WeatherManager->Reset();
    g_WeatherTimer = 0;
    ActivateWeather(Character::kNoWeather, true);
    g_PracticeSettings->Reset();
    outcome = 0;
    SetPhase(kIntro);
}
