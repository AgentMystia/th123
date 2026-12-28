#include "battle/hud.h"
#include "battle/gauge_health.h"
#include "graphics/renderer.h"

// The pool collects expired effects on its next update.
inline void PlayerGauge::RetireCardEffect(int slot) {
    if (card_effects[slot]) {
        --card_effects[slot]->lifetime;
        card_effects[slot] = 0;
    }
}

PlayerGauge::PlayerGauge() {
    for (int i = 0; i < kSlots; ++i) {
        card_effects[i] = 0;
    }
}

PlayerGauge::~PlayerGauge() {
    for (int i = 0; i < kSlots; ++i) {
        RetireCardEffect(i);
    }
}

void PlayerGauge::Load(char index, CDesignBase& upper, CDesignBase& lower, IEffectManager* pool) {
    side = index;
    effects = pool;
    upper.Find(health, 10 + side);
    upper.Find(damage, 15 + side);
    health->visible = true;
    damage->visible = true;
    upper.Find(markers[0], 20 + side * 5);
    upper.Find(markers[1], 21 + side * 5);
    upper.Find(markers[2], 22 + side * 5);

    for (int i = 0; i < kSlots; ++i) {
        lower.Find(spirit[i], 20 + side * 10 + i);
        spirit[i]->visible = true;
        lower.Find(full_orbs[i], 40 + side * 10 + i);
        lower.Find(orbs[i], 60 + side * 10 + i);
        orbs[i]->visible = true;
        lower.Find(broken_orbs[i], 80 + side * 10 + i);
        lower.Find(rebuilding[i], 100 + side * 10 + i);
    }
    for (int i = 0; i < kSlots; ++i) {
        lower.Find(card_gauges[i], 120 + side * 10 + i);
        lower.Find(card_backs[i], 140 + side * 10 + i);
        lower.Find(cost_frames[i], 200 + side * 10 + i);
        lower.Find(reserve_frames[i], 205 + side * 10 + i);
        cost_frames[i]->visible = true;
        RetireCardEffect(i);
    }
    card_width = static_cast<int>(card_gauges[0]->gage.width);
    card_scale = static_cast<int>(card_gauges[1]->gage.width) / card_width;
}

void PlayerGauge::Initialize(Character* fighter) {
    player = fighter;
    hp = player->hp;
    previous_hp = player->previous_hp;
    health->gage.Bind(&hp, 0, player->max_hp);
    damage->gage.Bind(&previous_hp, 0, player->max_hp);
    for (int i = 0; i < kSlots; ++i) {
        spirit[i]->gage.Bind(&player->spirit, i * 200.0, i * 200.0 + 200.0);
        rebuilding[i]->gage.Bind(&player->rebuild_progress, 0, Character::kRepairTime);
    }
    for (int i = 0; i < kSlots; ++i) {
        card_gauges[i]->gage.Bind(&player->card_gauge, 0, Character::kCardCost);
        RetireCardEffect(i);
    }
    for (int i = 0; i < 3; ++i) {
        if (markers[i]) {
            markers[i]->visible = false;
        }
    }
}

void PlayerGauge::Update() {
    char direction = player->player_index == 0 ? 1 : -1;
    UpdateGaugeHealth(*this);
    for (int i = 0; i < 3; ++i) {
        if (player->round_score > i) {
            markers[i]->visible = true;
        } else if (markers[i]) {
            markers[i]->visible = false;
        }
    }
    for (int i = 0; i < kSlots; ++i) {
        spirit[i]->visible = player->spirit < (i + 1) * Character::kOrbCapacity;
        full_orbs[i]->visible = !spirit[i]->visible;
        orbs[i]->visible = player->max_spirit > i * Character::kOrbCapacity;
        broken_orbs[i]->visible = !orbs[i]->visible;
        rebuilding[i]->visible = player->max_spirit == i * Character::kOrbCapacity;
    }

    int remaining = player->cards + player->deck.pile.size();
    if (player->hide_cards) {
        for (int i = 0; i < kSlots; ++i) {
            card_backs[i]->visible = true;
            cost_frames[i]->visible = true;
            reserve_frames[i]->visible = false;
            RetireCardEffect(i);
        }
        return;
    }
    for (int i = 0; i < kSlots; ++i) {
        card_gauges[i]->visible = player->cards == i && remaining > i;
    }
    int cost = 0;
    if (player->cards) {
        cost = player->hand[0].cost;
        if (player->weather == Character::kCheaperCards && cost > 1) {
            --cost;
        }
    }
    if (cost > remaining) {
        // Mark every remaining slot as part of an unaffordable card.
        cost = 15;
    }
    for (int i = 0; i < kSlots; ++i) {
        card_backs[i]->visible = false;
        cost_frames[i]->visible = i < cost && i < remaining;
        reserve_frames[i]->visible = i >= cost && i < remaining;
        if (i >= cost) {
            RetireCardEffect(i);
        }
    }
    // Only the first paid slot gets the lead effect. The remaining slots share
    // the second effect type. A playable cost cannot exceed the hand size.
    if (cost <= player->cards && cost > 0) {
        for (int i = 0; i < cost; ++i) {
            if (!card_effects[i]) {
                card_effects[i] = effects->Create(32 + (i > 0), card_gauges[i]->position.x,
                                                  card_gauges[i]->position.y, direction, 1, 0);
            }
        }
    } else {
        for (int i = 0; i < kSlots; ++i) {
            RetireCardEffect(i);
        }
    }
}

void PlayerGauge::DrawCards(float y) {
    if (!player->hide_cards) {
        g_Renderer.SetBlendMode(kBlendAlpha);
        for (int i = player->cards - 1; i >= 0; --i) {
            float x;
            if (i > 0) {
                if (!side) {
                    x = card_gauges[i]->position.x;
                } else {
                    x = card_gauges[i]->position.x - card_scale * card_width;
                }
                float scale = card_scale;
                player->hand[i].sprite.SetScale(scale, scale);
            } else {
                if (!side) {
                    x = card_gauges[i]->position.x;
                } else {
                    x = card_gauges[i]->position.x - card_width;
                }
                player->hand[i].sprite.SetScale(1, 1);
            }
            player->hand[i].sprite.Draw(x, card_gauges[i]->position.y + y);
        }
    }
}

namespace {

inline float PositionX(const CDesignObjectBase& element) {
    return element.position.x;
}

inline float PositionY(const CDesignObjectBase& element) {
    return element.position.y;
}

} // namespace

void PlayerGauge::CreateSpiritEffect(short id, int orb) {
    const float& x = PositionX(*orbs[orb]);
    const float& y = PositionY(*orbs[orb]);
    const char& direction = side == 0 ? 1 : -1;
    effects->Create(id, x, y, direction, 1, 0);
}
