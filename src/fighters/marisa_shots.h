#pragma once

#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/marisa.h"
#include "fighters/marisa_update.h"

namespace marisa_update {

using namespace action_update;

__forceinline bool TouchDown(Marisa& fighter, short sequence) {
    if (fighter.sequence == sequence) {
        fighter.CheckLedge();
    }
    fighter.speed.y -= fighter.gravity.y;
    return fighter.IsLanding() && fighter.sequence < sequence;
}

__forceinline void SettleShot(Marisa& fighter) {
    fighter.air_moves = 0;
    fighter.position.y = fighter.GroundHeight();
    fighter.Stop();
}

__forceinline bool LandShot(Marisa& fighter, short sequence) {
    if (TouchDown(fighter, sequence)) {
        fighter.SetSequence(sequence);
        fighter.air_moves = 0;
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return true;
    }
    return false;
}

// The direction of the fan reverses for the downward air shot.
template<bool charged>
__forceinline void Star(Marisa& fighter, int x, int y, int step) {
    fighter.collision = AttackObject::kHitContact;
    fighter.GainCardGauge(10);
    float parameters[] = {fighter.aim_angle + fighter.action_data[1] * step,
                          charged ? 10.0f : 7.0f, 0, charged ? 0.5f : 0.0f};
    fighter.Spawn(800, fighter.position.x + fighter.direction * x, fighter.position.y + y,
                  fighter.direction, 1, parameters, 4);
    fighter.PlayCharacterSound(0);
    ++fighter.action_data[1];
}

__forceinline void StarVolley(Marisa& fighter, int x, int y, int step) {
    if (fighter.action_data[0] > 0) {
        ++fighter.action_data[0];
        if (!fighter.charging) {
            if (fighter.action_data[0] % 3 == 1 && fighter.action_data[1] < 3) {
                Star<false>(fighter, x, y, step);
            }
        } else if (fighter.action_data[0] % 3 == 1 && fighter.action_data[1] < 5) {
            Star<true>(fighter, x, y, step);
        }
    }
}

__forceinline void CheckStarInput(Marisa& fighter) {
    if ((fighter.sequence == 0 || (fighter.sequence == 1 && fighter.sequence_time <= 4)) &&
        !fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
}

__forceinline bool StarCharge(Marisa& fighter, bool air, bool downward) {
    if (fighter.sequence == 1) {
        if ((!fighter.charging && fighter.sequence_time >= 2 &&
             (air ? fighter.sequence_time <= 4 : fighter.sequence_time < 5)) ||
            fighter.sequence_time > 15) {
            fighter.NextSequence();
            return true;
        }
        if (fighter.sequence_time == 5 && (!downward || fighter.charging == 1)) {
            fighter.CreateEffect(62, fighter.position.x - fighter.direction * (air ? 25 : 12),
                                 fighter.position.y + (air ? 125 : 100), fighter.direction, 1);
        }
    }
    return false;
}

template<bool high>
__forceinline void GroundStars(Marisa& fighter) {
    fighter.CheckLedge();
    CheckStarInput(fighter);
    StarVolley(fighter, high ? 96 : 94, high ? 130 : 102, -10);
    AdvanceOrIdle(fighter);
    if (StarCharge(fighter, false, false)) {
        return;
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        if (high) {
            Aim(fighter, -40, -20);
            fighter.TrackOpponent(-20, -55);
        } else {
            fighter.TrackOpponent(25, -25);
        }
        fighter.action_data[0] = 1;
        fighter.SpendSpirit(200, 45);
    }
}

template<bool downward>
__forceinline void AirStars(Marisa& fighter) {
    StarVolley(fighter, downward ? 69 : 80, downward ? 87 : 115, downward ? 10 : -10);
    AdvanceOrIdle(fighter);
    CheckStarInput(fighter);
    if (StarCharge(fighter, true, downward)) {
        return;
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        fighter.speed.x = -6;
        fighter.speed.y = 6;
        fighter.gravity.y = 0.5f;
        if (downward) {
            Aim(fighter, 20, 40);
            fighter.TrackOpponent(60, 20);
        } else {
            Aim(fighter, -10, 10);
            fighter.TrackOpponent(25, 25);
        }
        fighter.action_data[0] = 1;
        fighter.SpendSpirit(200, 45);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
}

__forceinline void LowStars(Marisa& fighter) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    if (fighter.action_data[0] >= 0) {
        --fighter.action_data[0];
        if (!fighter.action_data[0] && fighter.sequence < 4) {
            fighter.collision = AttackObject::kHitContact;
            fighter.PlayCharacterSound(0);
            fighter.GainCardGauge(5);
            float parameters[] = {
                RandomU32() % 30 - 15.0f, static_cast<float>(fighter.action_data[1] * 2 + 15),
                RandomU32() % 4 + 2.0f
            };
            fighter.Spawn(800, fighter.position.x + fighter.direction * 87, fighter.position.y + 67,
                          fighter.direction, 1, parameters, 3);
            fighter.action_data[0] = 4;
            ++fighter.action_data[1];
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kCrouching);
    }
    if (fighter.sequence == 3 && (!fighter.charging || fighter.sequence_time >= 30)) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        fighter.action_data[0] = 1;
        fighter.SpendSpirit(200, 45);
        fighter.CreateEffect(62, fighter.position.x + fighter.direction * 90,
                             fighter.position.y + 70, fighter.direction, 1);
    }
}

__forceinline void CheckBeamInput(Marisa& fighter) {
    if (fighter.sequence < 2 && !fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
}

template<bool air, bool charged>
__forceinline void FireBeam(Marisa& fighter) {
    float parameters[] = {
        static_cast<float>(fighter.action_data[2]), air ? 0.0f : 5.0f, charged ? 1.0f : 0.0f
    };
    fighter.Spawn(801, fighter.position.x + fighter.direction * (air ? 48 : 44),
                  fighter.position.y + (air ? 104 : 85), fighter.direction, 1, parameters, 3);
}

template<bool air>
__forceinline void Beam(Marisa& fighter) {
    if (air) {
        if (LandShot(fighter, 5)) {
            return;
        }
    } else {
        fighter.CheckLedge();
    }
    if (!fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
    if (fighter.sequence == 2 && fighter.frame == 2 && !fighter.frame_time) {
        if (air) {
            fighter.SpendSpirit(200, 60);
            fighter.collision = AttackObject::kHitContact;
            fighter.GainCardGauge(50);
            Aim(fighter, -40, 40);
            fighter.PlayCharacterSound(2);
        } else {
            Aim(fighter, -20, 20);
            fighter.PlayCharacterSound(2);
            fighter.SpendSpirit(200, 60);
            fighter.collision = AttackObject::kHitContact;
            fighter.GainCardGauge(50);
        }
        if (fighter.action_data[4]) {
            FireBeam<air, true>(fighter);
        } else {
            FireBeam<air, false>(fighter);
        }
    }
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 1 && (air || fighter.sequence_time > 0)) {
        if (air) {
            fighter.speed.y -= 0.01f;
        }
        if (!fighter.charging && fighter.sequence_time <= 9) {
            fighter.NextSequence();
            return;
        }
        if (air ? fighter.sequence_time > 30 : fighter.sequence_time >= 30) {
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time == 10) {
            if (air) {
                fighter.action_data[4] = 1;
            }
            fighter.CreateEffect(62, fighter.position.x - fighter.direction * 23,
                                 fighter.position.y + (air ? 107 : 93), fighter.direction, 1);
            if (!air) {
                fighter.action_data[4] = 1;
            }
        }
    }
    if (fighter.sequence == 3 && fighter.sequence_time > 20) {
        fighter.NextSequence();
        return;
    }
    if (air && fighter.sequence == 4 && EnteredFrame(fighter, 5)) {
        fighter.gravity.y = 0.6f;
    }
}

__forceinline bool HoldBeam(Marisa& fighter) {
    return (fighter.sequence == 1 && fighter.sequence_time > 4 &&
            (!fighter.charging || fighter.sequence_time > 25)) ||
           (fighter.sequence == 4 && fighter.sequence_time > 12);
}

__forceinline void FireAirSpread(Marisa& fighter) {
    float parameters[] = {0, 2, 4};
    fighter.Spawn(803, fighter.position.x + fighter.direction * 48,
                  fighter.position.y + 104, fighter.direction, 1, parameters, 3);
}

__forceinline void BeginOrbitShot(Marisa& fighter) {
    fighter.collision = AttackObject::kHitContact;
    fighter.orbit_attack_time = 40;
    fighter.orbit_mode = 1;
    fighter.action_data[0] = 1;
    fighter.SpendSpirit(200, 45);
}

} // namespace marisa_update
