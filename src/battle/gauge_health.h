#pragma once

#include "battle/character.h"

// Damage is immediate on the health bar, delayed on the second bar. Healing
// reverses the roles. The step truncates to an integer each tick.
template <class Gauge>
static __forceinline void UpdateGaugeHealth(Gauge& gauge) {
    if (gauge.hp < gauge.player->hp) {
        gauge.hp = gauge.hp + gauge.player->max_hp / 120 < gauge.player->hp ?
                   gauge.hp + gauge.player->max_hp / 120 : gauge.player->hp;
    } else {
        gauge.hp = gauge.player->hp;
    }
    if (gauge.previous_hp > gauge.player->previous_hp) {
        gauge.previous_hp =
            gauge.previous_hp - gauge.player->max_hp / 120 > gauge.player->previous_hp ?
            gauge.previous_hp - gauge.player->max_hp / 120 : gauge.player->previous_hp;
    } else {
        gauge.previous_hp = gauge.player->previous_hp;
    }
}
