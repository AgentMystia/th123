#pragma once

#include "core/math.h"
#include "fighters/action_update.h"
#include "fighters/reimu.h"

namespace reimu_update {

using namespace action_update;

// The angle in slot 2 is an integer in screen coordinates, distinct from the
// continuous bearing used by the homing amulets.
__forceinline void Aim(Reimu& fighter, short low, short high) {
    fighter.action_data[2] = -static_cast<short>(Atan2(
        fighter.opponent->position.y - fighter.position.y,
        (fighter.opponent->position.x - fighter.position.x) * fighter.direction));
    if (fighter.action_data[2] < low) {
        fighter.action_data[2] = low;
    }
    if (fighter.action_data[2] > high) {
        fighter.action_data[2] = high;
    }
}

enum ShotPose { kStanding, kUpward, kAir, kDownward };

template<ShotPose pose>
__forceinline void AimAmulets(Reimu& fighter) {
    if (pose == kUpward) {
        Aim(fighter, -60, -40);
        fighter.TrackOpponent(-35, -70);
    } else if (pose == kDownward) {
        fighter.TrackOpponent(65, 30);
        Aim(fighter, 40, 60);
    } else {
        fighter.TrackOpponent(35, -35);
        Aim(fighter, -30, 30);
    }
    fighter.action_data[0] = 1;
}

template<ShotPose pose, bool charged>
__forceinline void FireAmulets(Reimu& fighter, int x, int y) {
    fighter.collision = AttackObject::kHitContact;
    if (pose == kAir || pose == kDownward) {
        fighter.GainCardGauge(10);
    }
    if (!fighter.action_data[1]) {
        fighter.SpendSpirit(200, 45);
    }
    if (pose == kUpward) {
        fighter.GainCardGauge(10);
    }
    float parameters[] = {fighter.aim_angle + (fighter.action_data[1] - 2) * 5, 15, 0};
    if (pose == kStanding) {
        fighter.GainCardGauge(10);
    }
    if (charged) {
        for (int i = 0; i < 2; ++i) {
            parameters[0] = fighter.aim_angle + fighter.RandomBetween(-30, 30);
            parameters[1] = 15 - fighter.RandomBetween(0, 5);
            fighter.Spawn(800, fighter.position.x + fighter.direction * x, fighter.position.y + y,
                          fighter.direction, 1, parameters, 3);
        }
    } else {
        fighter.Spawn(800, fighter.position.x + fighter.direction * x, fighter.position.y + y,
                      fighter.direction, 1, parameters, 3);
    }
    fighter.PlayCharacterSound(0);
    ++fighter.action_data[1];
}

template<ShotPose pose>
__forceinline void AmuletVolley(Reimu& fighter, int x, int y) {
    const bool air = pose == kAir || pose == kDownward;
    if (air) {
        if (fighter.sequence == 8) {
            fighter.CheckLedge();
        }
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding() && fighter.sequence < 8) {
            fighter.SetSequence(8);
            fighter.air_moves = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.action_data[0] = 0;
            return;
        }
    } else {
        fighter.CheckLedge();
    }
    if (!fighter.sequence && !fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1) && fighter.charging == 1) {
        if (pose != kDownward) {
            fighter.SetSequence(4);
        }
        if (air) {
            fighter.CreateEffect(62, fighter.position.x - fighter.direction * 35,
                                 fighter.position.y + 135, fighter.direction, 1);
        } else {
            fighter.CreateEffect(62, fighter.position.x + fighter.direction * 65,
                                 fighter.position.y + 55, fighter.direction, 1);
        }
        if (pose == kDownward) {
            fighter.SetSequence(4);
        }
        return;
    }
    if (EnteredSequence(fighter, 2)) {
        AimAmulets<pose>(fighter);
    }
    if (fighter.sequence == 2 && fighter.sequence_time > (air ? 20 : 15)) {
        fighter.NextSequence();
        if (air) {
            fighter.gravity.y = 0.35f;
        }
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(air ? Character::kFalling : Character::kIdle);
    }
    if (fighter.sequence == 4 && fighter.sequence_time > 15) {
        fighter.NextSequence();
    }
    if (EnteredSequence(fighter, 6)) {
        AimAmulets<pose>(fighter);
    }
    if (fighter.sequence == 6 && fighter.sequence_time > (air ? 20 : 15)) {
        fighter.NextSequence();
        if (air) {
            fighter.gravity.y = 0.35f;
        }
    }
    if (air && EnteredSequence(fighter, 8)) {
        fighter.SetAction(Character::kFalling);
    }
    if (fighter.action_data[0] > 0) {
        if (!fighter.charging) {
            if (fighter.action_data[0] % 3 == 1 && fighter.action_data[1] < 5) {
                FireAmulets<pose, false>(fighter, x, y);
            }
        } else if (fighter.action_data[0] % 3 == 1 && fighter.action_data[1] < 5) {
            FireAmulets<pose, true>(fighter, x, y);
        }
        ++fighter.action_data[0];
    }
}

__forceinline void LowShot(Reimu& fighter) {
    fighter.CheckLedge();
    if (fighter.action_data[0] > 0) {
        ++fighter.action_data[0];
        if (fighter.action_data[4] && fighter.action_data[0] % 3 == 1 && fighter.action_data[1] < 5) {
            ++fighter.action_data[1];
        }
    }
    if (fighter.sequence == 2 && fighter.sequence_time > 10) {
        fighter.NextSequence();
        return;
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kCrouching);
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.collision = AttackObject::kHitContact;
        fighter.GainCardGauge(30);
        float parameters[] = {0, 0, 0};
        fighter.Spawn(807, fighter.position.x + fighter.direction * 94, fighter.position.y,
                      fighter.direction, -1, parameters, 3);
        parameters[2] = 1;
        fighter.Spawn(807, fighter.position.x + fighter.direction * 94, fighter.position.y,
                      fighter.direction, -1, parameters, 3);
        fighter.PlayCharacterSound(1);
        fighter.SpendSpirit(200, 45);
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kCrouching);
    }
}

template<ShotPose pose, bool charged>
__forceinline void FireOrb(Reimu& fighter) {
    if (pose == kDownward) {
        fighter.speed.x = -5;
        fighter.speed.y = 6.5f;
        fighter.gravity.y = 0.6f;
        fighter.action_values[2] = 45;
    } else {
        if (pose == kAir) {
            fighter.GainCardGauge(50);
        }
        Aim(fighter, -10, 10);
    }
    fighter.PlayCharacterSound(2);
    fighter.SpendSpirit(200, 60);
    fighter.collision = AttackObject::kHitContact;
    if (pose == kDownward) {
        fighter.GainCardGauge(50);
    }
    float parameters[] = {
        pose == kDownward ? fighter.action_values[2] : fighter.action_data[2], 10, 1,
        charged ? 1.0f : 0.0f
    };
    if (pose == kStanding) {
        fighter.GainCardGauge(50);
    }
    const int x = pose == kStanding ? 48 : pose == kAir ? 62 : 55;
    const int y = pose == kStanding ? 100 : pose == kAir ? 108 : 80;
    fighter.Spawn(801, fighter.position.x + fighter.direction * x,
                  fighter.position.y + y, fighter.direction, 1, parameters, 4);
}

__forceinline bool OrbShotLanded(Reimu& fighter, int start, int charged_start) {
    if (fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    if ((!fighter.sequence && fighter.frame >= start) ||
        (fighter.sequence == 2 && fighter.frame >= charged_start)) {
        fighter.gravity.y = 0.6f;
        fighter.speed.y -= fighter.gravity.y;
        return fighter.IsLanding();
    }
    return false;
}

__forceinline void AdvanceOrbShot(Reimu& fighter) {
    if (!fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
}

} // namespace reimu_update
