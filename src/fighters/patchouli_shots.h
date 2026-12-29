#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/patchouli.h"

namespace patchouli_update {

using namespace action_update;

// The spread rotates 15 degrees every third tick. The charged version
// starts farther from the target and fires two additional shots.
__forceinline void SpreadShot(Patchouli& fighter, int x, int y, float speed, bool charged) {
    fighter.collision = AttackObject::kHitContact;
    fighter.GainCardGauge(10);
    float shot[] = {-15 * fighter.action_data[1] + fighter.action_values[2] +
                    (charged ? 30 : 15), speed, 0};
    fighter.Spawn(800, fighter.position.x + x * fighter.direction,
                  fighter.position.y + y, fighter.direction, 1, shot, 3);
    fighter.PlayCharacterSound(0);
    ++fighter.action_data[1];
}

__forceinline void Spread(Patchouli& fighter, int x, int y, float speed, bool air) {
    if (fighter.action_data[0] > 0) {
        ++fighter.action_data[0];
        if (air) {
            if (!fighter.sequence && fighter.action_data[0] % 3 == 1
                && fighter.action_data[1] < 3) {
                SpreadShot(fighter, x, y, speed, false);
            }
            if (fighter.sequence == 1 && fighter.action_data[0] % 3 == 1 &&
                fighter.action_data[1] < 5) {
                SpreadShot(fighter, x, y, speed, true);
            }
        } else if (!fighter.sequence) {
            if (fighter.action_data[0] % 3 == 1 && fighter.action_data[1] < 3) {
                SpreadShot(fighter, x, y, speed, false);
            }
        } else if (fighter.action_data[0] % 3 == 1 && fighter.action_data[1] < 5) {
            SpreadShot(fighter, x, y, speed, true);
        }
    }
}

__forceinline void AimSpread(Patchouli& fighter, float minimum, float maximum) {
    fighter.action_values[2] = -Atan2(fighter.opponent->position.y - fighter.position.y,
        (fighter.opponent->position.x - fighter.position.x) * fighter.direction);
    if (fighter.action_values[2] < minimum) {
        fighter.action_values[2] = minimum;
    }
    if (fighter.action_values[2] > maximum) {
        fighter.action_values[2] = maximum;
    }
    fighter.action_data[0] = 1;
}

__forceinline void BeginSpread(Patchouli& fighter, float minimum, float maximum) {
    AimSpread(fighter, minimum, maximum);
    fighter.SpendSpirit(200, 40);
}

__forceinline bool ChargeSpread(Patchouli& fighter, int x, int y) {
    if (fighter.charging == 1) {
        if (x < 0) {
            fighter.CreateEffect(62, fighter.position.x - (-x) * fighter.direction,
                                 fighter.position.y + y, fighter.direction, 1);
        } else {
            fighter.CreateEffect(62, fighter.position.x + x * fighter.direction,
                                 fighter.position.y + y, fighter.direction, 1);
        }
        fighter.NextSequence();
        return true;
    }
    return false;
}

__forceinline void PrepareSpread(Patchouli& fighter, bool air) {
    if (!air || fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    if (!fighter.input.buttons[1]) {
        fighter.charging = false;
    }
    if (air && fighter.sequence <= 1) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.SetSequence(2);
            fighter.position.y = fighter.GroundHeight();
        }
    }
}

__forceinline bool AdvanceSpread(Patchouli& fighter, bool air) {
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(air ? Character::kFalling : Character::kIdle);
        return true;
    }
    if (air && EnteredSequence(fighter, 2)) {
        fighter.SetAction(air ? Character::kFalling : Character::kIdle);
        return true;
    }
    return false;
}

// Unlike the sequential spread, all shots in the fan appear on one tick.
__forceinline void FireFan(Patchouli& fighter, int x, int y, float count, float step, float first) {
    for (float i = 0; i < count; ++i) {
        float shot[] = {i * step - first, 15, 2};
        fighter.Spawn(800, fighter.position.x + x * fighter.direction,
                      fighter.position.y + y, fighter.direction, 1, shot, 3);
    }
}

__forceinline void Fan(Patchouli& fighter, int x, int y) {
    if (fighter.action_data[0] > 0) {
        fighter.action_data[0] = 0;
        if (!fighter.sequence) {
            fighter.collision = AttackObject::kHitContact;
            FireFan(fighter, x, y, 4, 40, 60);
        } else {
            fighter.collision = AttackObject::kHitContact;
            FireFan(fighter, x, y, 7, 25, 75);
        }
    }
}

__forceinline void BeginFan(Patchouli& fighter, bool air) {
    AimSpread(fighter, -10, 10);
    if (!air) {
        fighter.PlayCharacterSound(0);
    }
    fighter.SpendSpirit(200, 40);
    fighter.GainCardGauge(30);
    if (air) {
        fighter.PlayCharacterSound(0);
    }
}

__forceinline void FireRing(Patchouli& fighter, int first, int step, int end,
                            float speed, float kind, int x, int y) {
    float shot[3];
    shot[1] = speed;
    shot[2] = kind;
    for (int angle = first; angle < end; angle += step) {
        shot[0] = angle;
        fighter.Spawn(801, fighter.position.x + x * fighter.direction,
                      fighter.position.y + y, fighter.direction, 1, shot, 3);
    }
    shot[2] = 2;
    fighter.Spawn(801, fighter.position.x + x * fighter.direction,
                  fighter.position.y + y, fighter.direction, 1, shot, 3);
}

__forceinline void FirePair(Patchouli& fighter, int x, int y, int range) {
    fighter.collision = AttackObject::kHitContact;
    fighter.GainCardGauge(5);
    float shot[] = {RandomRange(range * 2) - static_cast<float>(range) + fighter.aim_angle,
                    27.5f, 6};
    fighter.Spawn(801, fighter.position.x + x * fighter.direction,
                  fighter.position.y + y, fighter.direction, 1, shot, 3);
    shot[2] = 7;
    fighter.Spawn(801, fighter.position.x + x * fighter.direction,
                  fighter.position.y + y, fighter.direction, 1, shot, 3);
    fighter.PlayCharacterSound(2);
    ++fighter.action_data[1];
}

__forceinline void PairedShots(Patchouli& fighter, int x, int y) {
    if (fighter.action_data[0] > 0) {
        ++fighter.action_data[0];
        if (!fighter.sequence) {
            if (fighter.action_data[0] % 2 == 1 && fighter.action_data[1] < 5) {
                FirePair(fighter, x, y, 4);
            }
        } else if (fighter.sequence == 1) {
            if (fighter.action_data[0] % 2 == 1 && fighter.action_data[1] < 10) {
                FirePair(fighter, x, y, 5);
            }
        }
    }
}

__forceinline void BeginPair(Patchouli& fighter, bool air) {
    fighter.action_data[0] = 1;
    if (air) {
        fighter.SpendSpirit(200, 48);
        fighter.TrackOpponent(10, -10);
    } else {
        fighter.TrackOpponent(10, -10);
        fighter.SpendSpirit(200, 48);
    }
}

__forceinline bool AirShotLanding(Patchouli& fighter, short last) {
    if (fighter.sequence == last) {
        fighter.CheckLedge();
    }
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding() && fighter.sequence < last) {
        fighter.SetSequence(last);
        fighter.air_moves = 0;
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return true;
    }
    return false;
}

} // namespace patchouli_update
