#pragma once

#include "fighters/action_update.h"

namespace action_update {

__forceinline void SpendSpellCard(CharacterEx& fighter) {
    fighter.UseCard(0, 0, 60);
    fighter.ReduceCardWeather();
    fighter.AdvanceWeather();
}

// The effect is placed relative to the fighter's facing direction.
__forceinline void SpellFlash(CharacterEx& fighter, int offset, int height) {
    fighter.PlayCommonSound(23);
    if (offset > 0) {
        fighter.CreateEffect(115, fighter.position.x + offset * fighter.direction,
                             fighter.position.y + height, fighter.direction, 1);
    } else if (offset < 0) {
        fighter.CreateEffect(115, fighter.position.x - (-offset) * fighter.direction,
                             fighter.position.y + height, fighter.direction, 1);
    } else {
        fighter.CreateEffect(115, fighter.position.x, fighter.position.y + height,
                             fighter.direction, 1);
    }
}

__forceinline void CastSpell(CharacterEx& fighter, int offset, int height) {
    fighter.pending_time_stop = 40;
    SpellFlash(fighter, offset, height);
    SpendSpellCard(fighter);
}

// These casts call SetTimeStop even though the setter only writes pending_time_stop.
__forceinline void CastWithTimeStop(CharacterEx& fighter, int offset, int height) {
    fighter.SetTimeStop(40);
    SpellFlash(fighter, offset, height);
    SpendSpellCard(fighter);
}

__forceinline void CastAtAnchor(CharacterEx& fighter, bool consume) {
    fighter.pending_time_stop = 40;
    fighter.PlayCommonSound(23);
    fighter.CreateEffect(115,
                         fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                         fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1);
    if (consume) {
        SpendSpellCard(fighter);
    }
}

__forceinline void SystemCard(CharacterEx& fighter, short activation_frame) {
    fighter.CheckLedge();
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, activation_frame)) {
        fighter.PlayCommonSound(55);
        fighter.CreateEffect(140, fighter.position.x, fighter.position.y + 100,
                             fighter.direction, 1);
        fighter.CreateEffect(140, fighter.position.x, fighter.position.y + 100,
                             fighter.direction, 1);
        fighter.CreateEffect(140, fighter.position.x, fighter.position.y + 100,
                             fighter.direction, 1);
        fighter.CreateEffect(141, fighter.position.x, fighter.position.y + 100,
                             fighter.direction, -1);
        fighter.CreateEffect(142, fighter.position.x, fighter.position.y, fighter.direction, -1);
    }
}

} // namespace action_update
