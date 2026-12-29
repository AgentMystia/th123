#pragma once

#include "fighters/story_input.h"

namespace story {

// Story phases can reduce ordinary damage while applying a separate multiplier
// to the damage accumulated for the next break. Animation frames can expose
// two different weak states.
__forceinline void ApplyArmor(CharacterEx& fighter, float defense, float rate,
                              float weak, float exposed) {
    fighter.guard_lock = 2;
    fighter.defense_scale = defense;
    fighter.damage_accumulation_scale = rate;
    fighter.stagger_scale = 0;
    fighter.story_armor_icon = 1;
    if (fighter.attack_frame->unknown_a0[2] == 1) {
        fighter.story_armor_icon = 3;
        fighter.damage_accumulation_scale = weak;
    }
    if (fighter.attack_frame->unknown_a0[2] == 2) {
        fighter.story_armor_icon = 3;
        fighter.damage_accumulation_scale = exposed;
    }
}

// The active phase decides the duration. Some cards have no recovery timer.
__forceinline void StartBreak(CharacterEx& fighter) {
    fighter.story_armor_icon = 2;
    fighter.story_armor_state = 2;
    fighter.TurnKeepingSpeed();
    fighter.SetAction(Character::kLastHit);
    fighter.CreateEffect(53, fighter.position.x, fighter.position.y + 100, fighter.direction, 1);
}

__forceinline void UpdateBreak(CharacterEx& fighter) {
    if (fighter.break_time > 0) {
        if (fighter.limit > 0 && fighter.limit < 100) {
            fighter.limit = 0;
        }
        if (fighter.break_time != 1 && fighter.hp > 0) {
            fighter.story_armor_icon = 2;
            fighter.guard_lock = 2;
            fighter.stagger_scale = 1;
            fighter.defense_scale = 1;
            --fighter.break_time;
            fighter.recovery_delay = 6000;
        } else {
            fighter.guard_lock = 0;
            fighter.break_time = 0;
            fighter.recovery_delay = 0;
            fighter.accumulated_damage = 0;
            fighter.counters[4] = 0;
            fighter.counters[kStep] = 1;
            fighter.counters[1] = 0;
            fighter.counters[kTimer] = 0;
            fighter.counters[0] = 0;
            fighter.story_armor_state = 1;
            if (fighter.hp > 0) {
                float parameters[] = {0, 0, 0};
                fighter.Spawn(1201, 180, 130, 1, 2, parameters, 3);
            }
        }
    }
    if (fighter.hp <= 0) {
        fighter.story_armor_icon = 0;
    }
}

} // namespace story
