#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/yukari.h"

namespace yukari_update {

using namespace action_update;

enum FanRange { kNearFan, kFarFan };
enum VolleyAxis { kHorizontal, kVertical };
enum ShotStance { kGroundShot, kAirShot };

// A fan sweeps across the captured aim over five volleys. Airborne
// versions spend spirit when the first projectiles appear.
__forceinline void FireFan(Yukari& fighter, ShotStance stance, bool charged, int x, int y) {
    if (fighter.action_data[1] % 3 == (stance == kAirShot && charged ? 1 : 0) &&
        fighter.action_data[2] < 5) {
        fighter.collision = AttackObject::kHitContact;
        if (stance == kAirShot && !fighter.action_data[2]) {
            fighter.SpendSpirit(200, 45);
        }
        for (int i = 0; i < (charged ? 75 : 45); i += 15) {
            float shot[3];
            shot[0] = fighter.action_values[2] - 20 + fighter.action_data[2] * 10 + i -
                      (charged ? 30 : 15);
            shot[1] = 10;
            shot[2] = 0;
            fighter.Spawn(800, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                          fighter.direction, 1, shot, 3);
        }
        fighter.GainCardGauge(10);
        fighter.PlayCharacterSound(2);
        ++fighter.action_data[2];
    }
}

__forceinline void AimFan(Yukari& fighter, int limit, bool pay_after) {
    fighter.action_values[2] = -Atan2(fighter.opponent->position.y - fighter.position.y,
                                      (fighter.opponent->position.x - fighter.position.x) *
                                      fighter.direction);
    if (pay_after) {
        fighter.SpendSpirit(200, 45);
    }
    if (fighter.action_values[2] < -limit) {
        fighter.action_values[2] = static_cast<float>(-limit);
    }
    if (fighter.action_values[2] > limit) {
        fighter.action_values[2] = static_cast<float>(limit);
    }
}

__forceinline void FanShot(Yukari& fighter, ShotStance stance, FanRange range) {
    if (stance == kGroundShot || fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    if (stance == kAirShot) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding() && fighter.sequence < 2) {
            fighter.action_data[0] = 0;
            fighter.SetSequence(2);
            fighter.air_moves = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    if (fighter.action_data[0] == 1) {
        int x = stance == kAirShot && range == kFarFan ? 232 : 82;
        int y = stance == kAirShot ? 104 : range == kFarFan ? 335 : 135;
        if (fighter.sequence == 0) {
            FireFan(fighter, stance, false, x, y);
        } else {
            FireFan(fighter, stance, true, x, y);
        }
        ++fighter.action_data[1];
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(stance == kAirShot ? Character::kFalling : Character::kIdle);
        return;
    }
    if (stance == kAirShot && EnteredSequence(fighter, 2)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 0) {
        if (range == kFarFan) {
            if (EnteredFrame(fighter, stance == kAirShot ? 5 : 4)) {
                fighter.SpendSpirit(200, 45);
                fighter.collision = AttackObject::kHitContact;
                float shot[3];
                shot[0] = 0;
                shot[1] = 0;
                shot[2] = 5;
                fighter.Spawn(800,
                    fighter.position.x + (stance == kAirShot ? 400 : 82) * fighter.direction,
                    fighter.position.y + (stance == kAirShot ? 100 : 335), fighter.direction, 1,
                    shot, 3);
            }
        } else {
            if (EnteredFrame(fighter, 2) && fighter.charging) {
                fighter.NextSequence();
                fighter.CreateEffect(62, fighter.position.x + 30 * fighter.direction,
                                     fighter.position.y + 190, fighter.direction, 1);
                return;
            }
            if (EnteredFrame(fighter, 3)) {
                fighter.action_data[0] = 1;
                AimFan(fighter, 30, stance == kGroundShot);
            }
        }
        if (stance == kAirShot && EnteredFrame(fighter, range == kFarFan ? 9 : 8)) {
            fighter.gravity.y = 0.6f;
        }
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 2)) {
            fighter.action_data[0] = 1;
            if (stance == kGroundShot) {
                fighter.SpendSpirit(200, 45);
            }
            AimFan(fighter, 30, false);
            if (stance == kGroundShot && range == kFarFan) {
                fighter.action_values[2] = 0;
            }
        }
        if (stance == kAirShot && EnteredFrame(fighter, 7)) {
            fighter.gravity.y = 0.6f;
        }
    }
}

__forceinline void OpenFan(Yukari& fighter, int y) {
    float opening[3];
    opening[0] = 0;
    opening[1] = 0;
    opening[2] = 3;
    fighter.Spawn(800, fighter.position.x, y ? fighter.position.y + y : fighter.position.y,
                  fighter.direction, -1, opening, 3);
}

// The low shot uses a floating-point sweep counter and also moves
// the origin fifteen units forward after every set of three.
__forceinline void LowFan(Yukari& fighter, ShotStance stance) {
    if (fighter.action_data[0] == 1) {
        if (fighter.sequence == 0 && fighter.action_data[1] % 3 == 0 &&
            fighter.action_values[1] < 5) {
            if (stance == kAirShot && fighter.action_values[1] == 0) {
                fighter.SpendSpirit(200, 45);
            }
            fighter.collision = AttackObject::kHitContact;
            for (float i = 0; i < 3; ++i) {
                float shot[3];
                if (stance == kAirShot) {
                    shot[0] = fighter.action_values[2] - fighter.action_values[1] * 10 +
                              i * 10 - 10;
                } else {
                    shot[0] = fighter.action_values[2] - 20 + fighter.action_values[1] * 5 +
                              i * 10 - 10;
                }
                shot[1] = 10;
                shot[2] = stance == kAirShot ? 2.0f : 1.0f;
                fighter.Spawn(800,
                    fighter.position.x + (20 + fighter.action_values[1] * 15) * fighter.direction,
                    stance == kAirShot ? fighter.position.y + 40 : fighter.position.y - 20,
                    fighter.direction, 1, shot, 3);
            }
            fighter.GainCardGauge(10);
            fighter.PlayCharacterSound(2);
            ++fighter.action_values[1];
        }
        ++fighter.action_data[1];
    }
}

__forceinline void LowAirShot(Yukari& fighter) {
    if (fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.sequence == 0 && fighter.frame >= 11 &&
        fighter.IsLanding() && fighter.sequence < 2) {
        fighter.action_data[0] = 0;
        fighter.SetSequence(2);
        fighter.air_moves = 0;
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return;
    }
    if (EnteredSequence(fighter, 0)) {
        OpenFan(fighter, 30);
    }
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    LowFan(fighter, kAirShot);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 5)) {
            fighter.action_data[0] = 1;
            fighter.action_values[2] = 80;
        }
        if (EnteredFrame(fighter, 12)) {
            fighter.gravity.y = 0.6f;
        }
    }
}

// Both halves of a volley share the same origin. The final parameter
// staggers their appearance, with the middle shot arriving first.
__forceinline void HeavyVolley(Yukari& fighter, int x, int y, float angle, VolleyAxis axis) {
    float shot[4];
    if (axis == kVertical) {
        for (float i = 0; i < 3; ++i) {
            shot[0] = -90;
            shot[1] = 10;
            shot[2] = 5;
            shot[3] = i * 5 + 10;
            fighter.Spawn(801, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                          fighter.direction, 1, shot, 4);
        }
        for (float i = 0; i < 3; ++i) {
            shot[0] = 90;
            shot[1] = 10;
            shot[2] = 6;
            shot[3] = i * 5 + 10;
            fighter.Spawn(801, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                          fighter.direction, 1, shot, 4);
        }
    } else {
        for (float i = 0; i < 2; ++i) {
            shot[0] = angle;
            shot[1] = 10;
            shot[2] = 0;
            shot[3] = i * 5 + 5;
            fighter.Spawn(801, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                          fighter.direction, 1, shot, 4);
        }
        for (float i = 0; i < 2; ++i) {
            shot[0] = angle;
            shot[1] = -10;
            shot[2] = 0;
            shot[3] = i * 5 + 5;
            fighter.Spawn(801, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                          fighter.direction, 1, shot, 4);
        }
        shot[0] = angle;
        shot[1] = 0;
        shot[2] = 0;
        shot[3] = 0;
        fighter.Spawn(801, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                      fighter.direction, 1, shot, 4);
    }
}

__forceinline void HeavyShot(Yukari& fighter, ShotStance stance, VolleyAxis axis, float angle) {
    if (stance == kGroundShot || fighter.sequence == 1) {
        fighter.CheckLedge();
    }
    if (stance == kAirShot && fighter.sequence < 1 && fighter.frame >= 4) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(1);
            return;
        }
    }
    if (!fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(stance == kAirShot ? Character::kFalling : Character::kIdle);
        return;
    }
    if (fighter.sequence == 0 && EnteredFrame(fighter, 4)) {
        fighter.collision = AttackObject::kHitContact;
        fighter.SpendSpirit(200, 60);
        fighter.GainCardGauge(50);
        fighter.PlayCharacterSound(3);
        if (stance == kAirShot) {
            fighter.speed.x = -5;
            fighter.speed.y = 7.5f;
            fighter.gravity.y = 0.5f;
        }
        HeavyVolley(fighter, stance == kAirShot ? 75 : 177, stance == kAirShot ? 85 : 90,
                    angle, axis);
    }
}

} // namespace yukari_update
