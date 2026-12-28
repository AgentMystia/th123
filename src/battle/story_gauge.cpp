#include "battle/hud.h"
#include "battle/gauge_health.h"

void StoryGauge::Bind() {
    hp = player->hp;
    previous_hp = player->previous_hp;
    health->gage.Bind(&hp, 0, player->max_hp);
    damage->gage.Bind(&previous_hp, 0, player->max_hp);
    clock[0]->number.Bind(&seconds);
    clock[1]->number.Bind(&seconds);
}

void StoryGauge::Initialize(Character* player) {
    this->player = player;
    Bind();
    seconds = 0;
    alpha = 0;
    clock[0]->visible = false;
    backdrop[0]->visible = false;
}

void StoryGauge::Load(CDesignBase& upper, CDesignBase& lower, IEffectManager* effects) {
    this->effects = effects;
    upper.Find(health, 11);
    upper.Find(damage, 16);
    health->visible = true;
    damage->visible = true;
    upper.Find(clock[0], 110);
    upper.Find(clock[1], 111);
    upper.Find(backdrop[0], 120);
    upper.Find(backdrop[1], 121);
}

void StoryGauge::Update() {
    UpdateGaugeHealth(*this);
    if (player->story_time >= 0) {
        seconds = player->story_time / 60.0;
        if (player->story_duration - player->story_time > 60 && alpha < 255) {
            alpha += 15;
        }
        clock[0]->SetColor((static_cast<unsigned long>(alpha) << 24) | 0xffffff);
        backdrop[0]->SetColor((static_cast<unsigned long>(alpha) << 24) | 0xffffff);
        clock[0]->visible = true;
        backdrop[0]->visible = true;
    } else if (alpha) {
        alpha -= 15;
        clock[0]->SetColor((static_cast<unsigned long>(alpha) << 24) | 0xffffff);
        backdrop[0]->SetColor((static_cast<unsigned long>(alpha) << 24) | 0xffffff);
        if (!alpha) {
            clock[0]->visible = false;
            backdrop[0]->visible = false;
        }
    }
}

// A story opponent shows the phase timer in place of a hand.
void StoryGauge::DrawCards(float) {}
