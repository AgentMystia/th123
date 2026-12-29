#pragma once

#include "core/math.h"
#include "fighters/action_update.h"
#include "fighters/sanae.h"

namespace sanae_update {

using namespace action_update;

// The first pass lays out the orbit, and the charged pass continues with
// wider radii. The angled variant rotates all offsets around the same anchor.
enum OrbitPattern { kHorizontal, kDiagonal, kLow };

template<OrbitPattern pattern, bool wide, bool air>
__forceinline void OrbitShot(Sanae& fighter) {
    float parameters[4];
    float x;
    float y;
    if (pattern == kLow) {
        parameters[0] = Cos(fighter.action_values[0]) * (wide ? 12 : 6) - 90;
        parameters[1] = 0;
        parameters[2] = 0;
        parameters[3] = fighter.action_values[0];
        x = Cos(-fighter.action_values[0]) * (wide ? 225 : 150);
        y = Sin(-fighter.action_values[0]) * (wide ? 50 : 25);
    } else {
        if (pattern == kDiagonal) {
            parameters[0] = Sin(-fighter.action_values[0]) * (wide && !air ? 5 : 4) + 45;
        } else {
            if (air) {
                parameters[0] = Sin(0 - fighter.action_values[0]) * (wide ? 5 : 4);
            } else {
                parameters[0] = 0;
                parameters[0] = Sin(parameters[0] - fighter.action_values[0]) * (wide ? 5 : 4);
            }
        }
        parameters[1] = 0;
        parameters[2] = 0;
        parameters[3] = fighter.action_values[0];
        if (wide) {
            x = Cos(-fighter.action_values[0]) * 100;
            y = Sin(-fighter.action_values[0]) * 200;
        } else {
            x = Cos(0 - fighter.action_values[0]) * 50;
            y = Sin(0 - fighter.action_values[0]) * 100;
        }
        if (pattern == kDiagonal) {
            float dx = Cos(-parameters[0]) * x - Sin(-parameters[0]) * y;
            float dy = Cos(-parameters[0]) * y + Sin(-parameters[0]) * x;
            x = dx;
            y = dy;
        }
    }
    fighter.Spawn(800,
                  fighter.position.x + (fighter.attack_frame->effect_x + x) * fighter.direction,
                  fighter.position.y - fighter.attack_frame->effect_y + y,
                  fighter.direction, 1, parameters, 4);
    fighter.action_values[0] += wide ? 30 : pattern == kLow ? 36 : 45;
    ++fighter.action_data[0];
}

template<OrbitPattern pattern, bool air>
__forceinline void OrbitVolley(Sanae& fighter) {
    if (!air || fighter.sequence == 4) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(4);
            return;
        }
    }
    if (!fighter.input.buttons[1] && !fighter.sequence) {
        fighter.charging = 0;
    }
    if (fighter.Advance()) {
        fighter.SetAction(pattern == kLow ? Character::kCrouching : Character::kIdle);
        return;
    }
    if (air && EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (air && pattern == kDiagonal) {
        if (!fighter.sequence) {
            if (!fighter.action_data[0]) {
                fighter.PlayCharacterSound(0);
            }
            if (fighter.action_data[0] <= 7) {
                OrbitShot<pattern, false, air>(fighter);
            }
        }
        if (fighter.sequence == 1) {
            if (fighter.action_data[0] == 8) {
                fighter.PlayCharacterSound(0);
            }
            if (fighter.charging && fighter.action_data[0] <= 19) {
                OrbitShot<pattern, true, air>(fighter);
            }
        }
    } else {
        if (!fighter.sequence && fighter.action_data[0] <= (pattern == kLow ? 9 : 7)) {
            if (!fighter.action_data[0]) {
                fighter.PlayCharacterSound(0);
            }
            OrbitShot<pattern, false, air>(fighter);
        }
        if (fighter.sequence == 1 && fighter.charging &&
            fighter.action_data[0] <= (pattern == kLow ? 21 : 19)) {
            if (fighter.action_data[0] == 8) {
                fighter.PlayCharacterSound(0);
            }
            OrbitShot<pattern, true, air>(fighter);
        }
    }
    ++fighter.action_data[1];
    if (EnteredSequence(fighter, 1)) {
        fighter.action_data[1] = 0;
        if (!fighter.charging) {
            fighter.NextSequence();
            return;
        }
        if (pattern == kLow) {
            fighter.CreateEffect(62, fighter.position.x - fighter.direction * 37,
                                 fighter.position.y + 114, fighter.direction, 1);
        } else {
            fighter.CreateEffect(62, fighter.position.x + fighter.direction * 37,
                                 fighter.position.y + 203, fighter.direction, 1);
        }
    }
    if (fighter.sequence == 1 && fighter.sequence_time > 20) {
        fighter.NextSequence();
        return;
    }
    if (air && pattern == kHorizontal && fighter.sequence == 3 && EnteredFrame(fighter, 3)) {
        fighter.gravity.y = 0.5f;
    }
    if (EnteredSequence(fighter, 3)) {
        if (!air && pattern == kHorizontal) {
            fighter.assist_active[0] = true;
        }
        fighter.PlayCharacterSound(1);
        fighter.GainCardGauge(30);
        if (air || pattern != kHorizontal) {
            fighter.assist_active[0] = true;
        }
        fighter.SpendSpirit(200, 45);
        fighter.collision = AttackObject::kHitContact;
    }
    if (air && pattern == kDiagonal && fighter.sequence == 3 && EnteredFrame(fighter, 3)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void SpendShot(Sanae& fighter) {
    fighter.collision = AttackObject::kHitContact;
    fighter.SpendSpirit(200, 60);
    fighter.GainCardGauge(50);
}

__forceinline void StraightShot(Sanae& fighter, float sequence) {
    fighter.PlayCharacterSound(2);
    float parameters[] = {0, 20, sequence};
    fighter.Spawn(805, fighter.position.x + fighter.direction * 65, fighter.position.y + 112,
                  fighter.direction, 1, parameters, 3);
    SpendShot(fighter);
}

__forceinline void LowShot(Sanae& fighter) {
    fighter.PlayCharacterSound(2);
    float parameters[] = {0, 0, 3};
    fighter.Spawn(807, fighter.position.x - fighter.direction * 20, fighter.position.y + 20,
                  fighter.direction, -1, parameters, 3);
    SpendShot(fighter);
}

__forceinline void AssistShot(Sanae& fighter, bool air) {
    if (!air) {
        fighter.CheckLedge();
    }
    if (!fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time == 10) {
            if (fighter.charging) {
                fighter.action_data[0] = 1;
                if (air) {
                    fighter.CreateEffect(62, fighter.position.x + fighter.direction * 23,
                                         fighter.position.y + 133, fighter.direction, 1);
                } else {
                    fighter.CreateEffect(62, fighter.position.x - fighter.direction * 26,
                                         fighter.position.y + 157, fighter.direction, 1);
                }
            } else {
                fighter.NextSequence();
                return;
            }
        }
        if (fighter.sequence_time == 35) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(air ? Character::kIdle : Character::kCrouching);
    }
    if (air && EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kFalling);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(2);
        float parameters[] = {0, 0, 0};
        fighter.Spawn(806, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1, parameters, 3);
    }
    if (fighter.sequence == 2) {
        if (EnteredFrame(fighter, 1)) {
            fighter.PlayCharacterSound(3);
            fighter.assist_active[1] = true;
            fighter.SpendSpirit(200, 60);
            fighter.GainCardGauge(50);
            fighter.collision = AttackObject::kHitContact;
        }
        if (air && EnteredFrame(fighter, 6)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

} // namespace sanae_update
