#include "battle/hud.h"
#include "battle/battle_manager.h"
#include "battle/character.h"

CInfoManagerStory::~CInfoManagerStory() {
    Clear();
}

void CInfoManagerStory::Load() {
    CInfoManagerBase::Load();
    upper.Load("data/battle/battleUpperStory.dat");
    lower.Load("data/battle/battleUnderStory.dat");
    player.Load(0, upper, lower, &effects);
    opponent.Load(upper, lower, &effects);
}

void CInfoManagerStory::ReplaceOpponent() {
    Character* next = g_BattleManager->players[1];
    combos[1].Initialize(&combo_layout, next);
    portraits[1] = &next->portrait;
    opponent.Initialize(next);
    card_banners[1].Initialize(&next->deck, 1);
}

void CInfoManagerStory::BindOpponent() {
    opponent.Bind();
}

void CInfoManagerStory::Initialize() {
    Character* players[2];
    time = 0;
    effects.ReleaseAll();
    for (int i = 0; i < 2; ++i) {
        players[i] = g_BattleManager->players[i];
        combos[i].Initialize(&combo_layout, players[i]);
        portraits[i] = &players[i]->portrait;
    }
    player.Initialize(players[0]);
    card_banners[0].Initialize(&players[0]->deck, 0);
    opponent.Initialize(players[1]);
    card_banners[1].Initialize(&players[1]->deck, 1);
    slide_time = 30;
}

void CInfoManagerStory::Update() {
    player.Update();
    opponent.Update();
    for (int i = 0; i < 2; ++i) {
        combos[i].Update();
        card_banners[i].Update();
    }
    effects.Update();
    ++time;
}

void CInfoManagerStory::CreateSpiritEffect(int effect, int side, int orb) {
    if (side == 0) {
        player.CreateSpiritEffect(static_cast<short>(effect), orb);
    }
}
