#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/sakuya.h"

#include <math.h>

namespace sakuya_update {

using namespace action_update;

enum ShotStance { kGroundShot, kAirShot };
enum FanMode { kLevelFan, kHighFan, kLowFan, kCrouchFan };

// Reset the air action count only after the landing sequence takes effect.
__forceinline void RecoverShot(Sakuya& fighter, short sequence) {
    fighter.SetSequence(sequence);
    fighter.air_moves = 0;
    fighter.position.y = fighter.GroundHeight();
    fighter.Stop();
}

__forceinline void FireFan(Sakuya& fighter, ShotStance stance, int count) {
    if (fighter.action_data[1] % 3 == 0 && fighter.action_data[2] < count) {
        fighter.collision = AttackObject::kHitContact;
        for (int i = 0; i < 15; i += 5) {
            float shot[3];
            if (stance == kGroundShot) {
                shot[0] = fighter.action_values[2] - 4 + fighter.action_data[2] * 2 + i - 5;
            } else {
                shot[0] = fighter.action_values[2] + 4 - fighter.action_data[2] * 2 + i - 5;
            }
            shot[1] = 5;
            shot[2] = 0;
            int radius = stance == kGroundShot ? 40 : 80;
            int height = stance == kGroundShot ? 125 : 100;
            fighter.Spawn(800, fighter.position.x + Cos(-shot[0]) * radius * fighter.direction,
                          fighter.position.y + Sin(-shot[0]) * radius + height, fighter.direction,
                          1, shot, 3);
        }
        fighter.GainCardGauge(10);
        fighter.PlayCharacterSound(0);
        ++fighter.action_data[2];
    }
}

__forceinline void CrouchFan(Sakuya& fighter) {
    if (fighter.action_data[1] % 3 == 0 && fighter.action_data[2] < 5) {
        fighter.collision = AttackObject::kHitContact;
        for (int i = -50; i < -35; i += 5) {
            float shot[3];
            shot[0] = static_cast<float>(i - fighter.action_data[2] * 6);
            shot[1] = 5;
            shot[2] = 0;
            fighter.Spawn(800, fighter.position.x + (Cos(-shot[0]) * 70 + 50) * fighter.direction,
                          fighter.position.y + Sin(-shot[0]) * 70 + 75, fighter.direction, 1, shot,
                          3);
        }
        fighter.GainCardGauge(10);
        fighter.PlayCharacterSound(0);
        ++fighter.action_data[2];
    }
}

__forceinline void LaunchFan(Sakuya& fighter, ShotStance stance,
                              int low, int high, bool upwards) {
    if (stance == kAirShot) {
        fighter.speed.x = upwards ? -4.0f : -6.0f;
        fighter.speed.y = upwards ? 12.0f : 9.0f;
        fighter.gravity.y = 0.7f;
    }
    fighter.action_values[2] = -Atan2(fighter.opponent->position.y - fighter.position.y,
                                      (fighter.opponent->position.x - fighter.position.x) *
                                      fighter.direction);
    if (fighter.action_values[2] < low) {
        fighter.action_values[2] = static_cast<float>(low);
    }
    if (fighter.action_values[2] > high) {
        fighter.action_values[2] = static_cast<float>(high);
    }
    fighter.action_data[0] = 1;
    fighter.SpendSpirit(200, 45);
}

__forceinline void FanShot(Sakuya& fighter, ShotStance stance, FanMode mode,
                            int low, int high) {
    if (stance == kGroundShot) {
        fighter.CheckLedge();
    }
    if (stance == kGroundShot && !fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    if (fighter.action_data[0] == 1) {
        if (fighter.sequence == 0) {
            if (mode == kCrouchFan) {
                CrouchFan(fighter);
            } else {
                FireFan(fighter, stance, 5);
            }
        } else if (stance == kGroundShot || mode == kHighFan || fighter.sequence == 1) {
            FireFan(fighter, stance,
                    mode == kCrouchFan || (mode == kHighFan && stance == kAirShot) ? 5 : 7);
        }
        ++fighter.action_data[1];
    }
    if (fighter.Advance()) {
        fighter.SetAction(mode == kCrouchFan ? Character::kCrouching : Character::kIdle);
    }
    if (EnteredSequence(fighter, 1)) {
        if (stance == kAirShot) {
            fighter.SetAction(Character::kFalling);
        } else {
            fighter.SetAction(mode == kCrouchFan ? Character::kCrouching : Character::kIdle);
        }
        return;
    }
    if (stance == kAirShot && EnteredSequence(fighter, 2)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 0) {
        if (mode == kCrouchFan) {
            if (EnteredFrame(fighter, 5)) {
                fighter.action_data[0] = 1;
                fighter.SpendSpirit(200, 45);
            }
        } else {
            if (EnteredFrame(fighter, 4) && fighter.charging) {
                fighter.NextSequence();
                if (stance == kGroundShot) {
                    fighter.CreateEffect(62, fighter.position.x - 40 * fighter.direction,
                                         fighter.position.y + 136, fighter.direction, 1);
                } else {
                    fighter.CreateEffect(62, fighter.position.x + 30 * fighter.direction,
                                         fighter.position.y + 130, fighter.direction, 1);
                }
            }
            if (EnteredFrame(fighter, stance == kAirShot ? 5 : 6)) {
                LaunchFan(fighter, stance, low, high, false);
            }
        }
    }
    if (mode != kCrouchFan && fighter.sequence == 1 &&
        EnteredFrame(fighter, stance == kAirShot ? 2 : 3)) {
        LaunchFan(fighter, stance, low, high, mode == kLowFan);
    }
}

enum HeavyPattern { kSweep, kColumn, kDescending };

__forceinline void Sweep(Sakuya& fighter, ShotStance stance) {
    if (fighter.sequence == 0 && fighter.action_data[0] > 0) {
        if (fighter.action_data[0] % 2 == 1 && fighter.action_data[0] <= 13) {
            fighter.action_values[0] += 3;
            fighter.PlayCharacterSound(1);
            float shot[3];
            shot[0] = stance == kGroundShot ? 30 - fighter.action_values[0] :
                                             fighter.action_values[0] + 5;
            shot[1] = 20;
            shot[2] = stance == kGroundShot ? 0.0f : 3.0f;
            if (stance == kGroundShot) {
                fighter.Spawn(803,
                              fighter.position.x + (Cos(-shot[0]) * 80 + 20) * fighter.direction,
                              fighter.position.y + Sin(-shot[0]) * 80 + 100, fighter.direction, 1,
                              shot, 3);
            } else {
                fighter.Spawn(803, fighter.position.x + Cos(-shot[0]) * 80 * fighter.direction,
                              fighter.position.y + Sin(-shot[0]) * 80 + 100, fighter.direction, 1,
                              shot, 3);
            }
        }
        ++fighter.action_data[0];
    }
}

__forceinline void PayForHeavyShot(Sakuya& fighter) {
    fighter.SpendSpirit(200, 60);
    fighter.collision = AttackObject::kHitContact;
    fighter.GainCardGauge(50);
}

__forceinline void FireColumn(Sakuya& fighter, ShotStance stance,
                              HeavyPattern pattern, bool charged) {
    fighter.PlayCharacterSound(pattern == kSweep ? 1 : 2);
    PayForHeavyShot(fighter);
    for (float i = 0; i < (charged ? 7 : 5); ++i) {
        float shot[3];
        if (charged) {
            shot[0] = 3 - i;
            shot[1] = 35 - fabs(i - 3);
        } else {
            shot[0] = 2 - i;
            shot[1] = 30 - fabs(2 - i) * 2;
        }
        shot[2] = 0;
        if (stance == kAirShot) {
            fighter.Spawn(801, fighter.position.x + 80 * fighter.direction,
                          fighter.position.y + 60 + i * 20, fighter.direction, 1, shot, 3);
        } else if (charged) {
            fighter.Spawn(801, fighter.position.x + 77 * fighter.direction,
                          fighter.position.y + 25 + i * 15, fighter.direction, 1, shot, 3);
        } else {
            fighter.Spawn(801, fighter.position.x + 77 * fighter.direction,
                          fighter.position.y + 40 + i * 20, fighter.direction, 1, shot, 3);
        }
    }
}

__forceinline void DescendingVolley(Sakuya& fighter, int count) {
    fighter.PlayCharacterSound(2);
    PayForHeavyShot(fighter);
    for (float i = 0; i < count; ++i) {
        float shot[3];
        shot[0] = 60 - i * 2;
        shot[1] = 30 - fabs(2 - i) * 2;
        shot[2] = 0;
        fighter.Spawn(801, fighter.position.x + (i * 20 + 10) * fighter.direction,
                      fighter.position.y + 30 + i * 6, fighter.direction, 1, shot, 3);
    }
    fighter.speed.x = -5;
    fighter.speed.y = 10;
    fighter.gravity.y = 0.5f;
}

__forceinline void HeavyShot(Sakuya& fighter, ShotStance stance, HeavyPattern pattern) {
    if (stance == kGroundShot) {
        fighter.CheckLedge();
        if (!fighter.input.buttons[2]) {
            fighter.charging = 0;
        }
        if (pattern == kSweep) {
            Sweep(fighter, stance);
        }
        AdvanceOrIdle(fighter);
        if (EnteredSequence(fighter, 1)) {
            fighter.SetAction(Character::kIdle);
            return;
        }
    }
    if (fighter.sequence == 0) {
        if (pattern != kSweep && EnteredFrame(fighter, stance == kGroundShot ? 5 : 4) &&
            fighter.charging) {
            fighter.NextSequence();
            fighter.CreateEffect(62, fighter.position.x - 6 * fighter.direction,
                                 fighter.position.y + 203, fighter.direction, 1);
        }
        if (pattern == kSweep && EnteredFrame(fighter, stance == kGroundShot ? 4 : 5)) {
            fighter.action_data[0] = 1;
            PayForHeavyShot(fighter);
        }
        if (pattern == kColumn && EnteredFrame(fighter, stance == kGroundShot ? 7 : 5)) {
            FireColumn(fighter, stance, pattern, false);
        }
        if (pattern == kDescending && EnteredFrame(fighter, 6)) {
            DescendingVolley(fighter, 5);
        }
        if (stance == kAirShot && pattern != kDescending && EnteredFrame(fighter, 7)) {
            fighter.gravity.y = 0.5f;
        }
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, stance == kAirShot ? 2 : 7)) {
            if (pattern == kSweep && stance == kAirShot) {
                fighter.action_data[0] = 1;
                PayForHeavyShot(fighter);
            } else if (pattern == kDescending) {
                DescendingVolley(fighter, 7);
            } else {
                FireColumn(fighter, stance, pattern, true);
            }
        }
        if (stance == kAirShot && pattern != kDescending && EnteredFrame(fighter, 4)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void LowHeavyShot(Sakuya& fighter) {
    fighter.CheckLedge();
    if (fighter.sequence < 2 && !fighter.input.buttons[2]) {
        fighter.action_data[4] = 1;
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kCrouching);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kCrouching);
    }
    if (fighter.sequence == 0 && EnteredFrame(fighter, 5)) {
        fighter.PlayCharacterSound(2);
        fighter.collision = AttackObject::kHitContact;
        fighter.SpendSpirit(200, 60);
        fighter.GainCardGauge(50);
        for (float i = 0; i < 5; ++i) {
            float shot[3];
            shot[0] = -25 - i * 3;
            shot[1] = 30 - fabs(2 - i) * 2;
            shot[2] = 0;
            fighter.Spawn(801, fighter.position.x + (Cos(-shot[0]) * 100 - 37) * fighter.direction,
                          fighter.position.y + 35 + Sin(-shot[0]) * 100, fighter.direction, 1, shot,
                          3);
        }
    }
}

} // namespace sakuya_update
