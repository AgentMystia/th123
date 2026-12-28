#include "battle/hud.h"
#include "battle/battle_manager.h"
#include "battle/character.h"

CInfoManagerBase::~CInfoManagerBase() {}

void CInfoManagerBase::Load() {
    effects.Load("data/infoEffect/effect.pat", 0);
    combo_layout.Load();
}

void CInfoManagerBase::Clear() {
    upper.Clear();
    lower.Clear();
    combo_layout.Clear();
    effects.Clear();
}

CInfoManager::~CInfoManager() {
    Clear();
}

void CInfoManager::Load() {
    CInfoManagerBase::Load();
    upper.Load("data/battle/battleUpper.dat");
    lower.Load("data/battle/battleUnder.dat");
    gauges[0].Load(0, upper, lower, &effects);
    gauges[1].Load(1, upper, lower, &effects);
    for (int i = 0; i < 2; ++i) {
        upper.Find(weather_clock[i], 100 + i);
        weather_clock[i]->number.Bind(&weather_time);
    }
    slide_time = 0;
}

void CInfoManager::Initialize() {
    Character* players[2];
    slide_time = 0;
    time = 0;
    effects.ReleaseAll();
    for (int i = 0; i < 2; ++i) {
        players[i] = g_BattleManager->players[i];
        combos[i].Initialize(&combo_layout, players[i]);
        gauges[i].Initialize(players[i]);
        card_banners[i].Initialize(&players[i]->deck, static_cast<char>(i));
        portraits[i] = &players[i]->portrait;
    }
}

void CInfoManager::Update() {
    for (int i = 0; i < 2; ++i) {
        gauges[i].Update();
        combos[i].Update();
        card_banners[i].Update();
    }
    weather_time = g_WeatherTimer / 10.0;
    weather_clock[0]->visible = g_WeatherId == Character::kNoWeather;
    weather_clock[1]->visible = g_WeatherId != Character::kNoWeather;
    effects.Update();
    ++time;
}

void CInfoManager::CreateSpiritEffect(int effect, int player, int orb) {
    gauges[player].CreateSpiritEffect(static_cast<short>(effect), orb);
}
