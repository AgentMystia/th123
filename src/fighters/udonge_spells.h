#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/udonge.h"
#include "fighters/action_update.h"
#include "fighters/spell_update.h"

namespace udonge_update {

using namespace action_update;

// The aerial cards can land only during their recovery sequence.
__forceinline bool LandAfterCard(Udonge& fighter) {
    if (fighter.IsLanding()) {
        fighter.Stop();
        fighter.position.y = fighter.GroundHeight();
        fighter.SetAction(Character::kLand);
        return true;
    }
    return false;
}

__forceinline void CastStraight(Udonge& fighter, bool airborne) {
    if (EnteredFrame(fighter, 6)) {
        float args[3] = { 0, 10, 0 };
        fighter.Spawn(850, fighter.position.x + 60 * fighter.direction,
                      fighter.position.y + (airborne ? 135 : 100), fighter.direction, 1, args, 3);
        fighter.PlayCharacterSound(12);
        if (airborne) {
            fighter.speed.x = -7;
            fighter.speed.y = 6;
            fighter.gravity.y = 0.35f;
        }
    }
}

__forceinline void SpellRing(Udonge& fighter, float phase, float delay) {
    for (float i = 0; i < 6; ++i) {
        float args[4] = { phase ? 60 * i + phase : 60 * i, 25, 0, delay };
        fighter.Spawn(852, fighter.position.x + Cos(-args[0]) * 100 * fighter.direction,
                      fighter.position.y + 130 + Sin(-args[0]) * 100,
                      fighter.direction, 1, args, 4);
    }
}

__forceinline void CastRing(Udonge& fighter, bool airborne) {
    if (EnteredSequence(fighter, 1)) {
        SpellRing(fighter, 0, 5);
        SpellRing(fighter, 30, 20);
        SpellRing(fighter, 60, 35);
    }
    if (!fighter.sequence && fighter.frame == 7 && !fighter.frame_time) {
        CastWithTimeStop(fighter, 0, 100);
    }
}

__forceinline void RepeatingSpell(Udonge& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 10 == 0 && fighter.action_data[0] < 10) {
            float args[3] = { 0, 25, 0 };
            if (fighter.action_data[0] == 9) {
                args[2] = 3;
            }
            fighter.Spawn(853, fighter.position.x + 60 * fighter.direction,
                          fighter.position.y + 100, fighter.direction, 1, args, 3);
            fighter.PlayCharacterSound(12);
            ++fighter.action_data[0];
        }
        if (fighter.sequence_time >= 120) {
            fighter.NextSequence();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.sequence_time = 0;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 3)) {
        CastWithTimeStop(fighter, -45, 143);
    }
}

__forceinline void RisingSpell(Udonge& fighter) {
    fighter.CheckLedge();
    if (fighter.sequence <= 1) {
        fighter.SetSpellBackground(0, 2);
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kIdle);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 2)) {
            CastWithTimeStop(fighter, 28, 57);
        }
        if (EnteredFrame(fighter, 4)) {
            fighter.PlayCharacterSound(57);
            float args[3] = { -35, 0, 0 };
            fighter.Spawn(854, fighter.position.x + 20 * fighter.direction,
                          fighter.position.y + 145, fighter.direction, 1, args, 3);
        }
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 90) {
        fighter.NextSequence();
    }
}

__forceinline void CastPulse(Udonge& fighter, bool airborne) {
    if (!fighter.sequence && fighter.frame == 7 && !fighter.frame_time) {
        CastWithTimeStop(fighter, 0, 100);
    }
}

__forceinline void Scatter(Udonge& fighter, float* args, int x) {
    for (int angle = 0; angle < 360; angle += 60) {
        args[0] = static_cast<float>(RandomRange(30)) + (angle + 30.0f);
        args[1] = 10;
        args[2] = 8;
        if (args[0] >= 0 && args[0] <= 180) {
            fighter.Spawn(856, fighter.position.x + x * fighter.direction, fighter.position.y,
                          fighter.direction, 1, args, 3);
        } else {
            fighter.Spawn(856, fighter.position.x + x * fighter.direction, fighter.position.y,
                          fighter.direction, -1, args, 3);
        }
    }
}

__forceinline void ScatteredSpell(Udonge& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 3)) {
        CastWithTimeStop(fighter, -45, 143);
    }
    if (EnteredFrame(fighter, 5)) {
        float args[3] = { 0, 10, 0 };
        fighter.Spawn(856, fighter.position.x + 150 * fighter.direction, fighter.position.y + 110,
                      fighter.direction, 1, args, 3);
        Scatter(fighter, args, 150);
        fighter.PlayCharacterSound(55);
    }
}

__forceinline void DoubleSpell(Udonge& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 2)) {
        CastWithTimeStop(fighter, -47, 122);
    }
    if (EnteredFrame(fighter, 4)) {
        float args[3] = { 0, 40, 9 };
        fighter.Spawn(857, fighter.position.x + 70 * fighter.direction, fighter.position.y + 96,
                      fighter.direction, 1, args, 3);
        args[2] = 1;
        fighter.Spawn(857, fighter.position.x + 70 * fighter.direction, fighter.position.y + 96,
                      fighter.direction, 1, args, 3);
        Scatter(fighter, args, 96);
        fighter.PlayCharacterSound(5);
    }
}

__forceinline void HighAngleSpell(Udonge& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(0, 2);
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 3)) {
        CastWithTimeStop(fighter, 35, 160);
    }
    if (EnteredFrame(fighter, 6)) {
        float args[3] = { 80, 40, 0 };
        fighter.Spawn(858, fighter.position.x + 50 * fighter.direction,
                      fighter.position.y + 50, fighter.direction, 1, args, 3);
    }
}

__forceinline void FieldSpell(Udonge& fighter, bool centered) {
    fighter.CheckLedge();
    if (fighter.sequence <= 2) {
        fighter.SetSpellBackground(0, 2);
    }
    if (centered && fighter.sequence >= 1) {
        fighter.fade_spell_time = 420;
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 4)) {
        fighter.SetTimeStop(40);
        fighter.PlayCommonSound(23);
        fighter.CreateEffect(115,
            fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
            fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1);
        SpendSpellCard(fighter);
    }
    if (EnteredSequence(fighter, 1)) {
        if (centered) {
            fighter.PlayCharacterSound(8);
            float args[3] = { 10, 0, 0 };
            fighter.Spawn(861, 640, 400, fighter.direction, 1, args, 3);
        } else {
            fighter.PlayCharacterSound(18);
            float args[3] = { 0, 0, 0 };
            fighter.Spawn(860, fighter.position.x, fighter.position.y + 120,
                          fighter.direction, 1, args, 3);
        }
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 25) {
        fighter.NextSequence();
    }
}

} // namespace udonge_update
