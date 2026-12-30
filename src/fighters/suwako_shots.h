#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/suwako.h"

namespace suwako_update {

using namespace action_update;

__forceinline void ShotAtAnchor(Suwako& fighter, int id, float* params, int count) {
    fighter.Spawn(id, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                  fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1, params,
                  count);
}

__forceinline void ChargeFlash(Suwako& fighter) {
    fighter.CreateEffect(62, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                         fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1);
}

__forceinline bool ShotLanding(Suwako& fighter, int landing, bool reset_moves = true) {
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding()) {
        fighter.SetSequence(landing);
        if (reset_moves) {
            fighter.air_moves = 0;
        }
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return true;
    }
    return false;
}

__forceinline void ScatterShot(Suwako& fighter, bool crouching, bool airborne) {
    if (fighter.action_data[0] == 1) {
        fighter.PlayCharacterSound(0);
        fighter.collision = AttackObject::kHitContact;
    }
    float params[3];
    if (airborne) {
        fighter.TrackOpponent(45, 20);
        params[0] = static_cast<float>(RandomRange(15)) + fighter.aim_angle - 7;
    } else if (crouching) {
        params[0] = static_cast<float>(RandomRange(30)) - 15 + fighter.aim_angle;
    } else {
        params[0] = static_cast<float>(RandomRange(15)) - 7 + fighter.aim_angle;
    }
    params[1] = 7;
    params[2] = 0;
    ShotAtAnchor(fighter, 800, params, 3);
}

__forceinline void ScatterVolley(Suwako& fighter, bool crouching, bool airborne) {
    if (fighter.action_data[0] > 0) {
        if (fighter.sequence == 0 && fighter.action_data[0] % 3 == 1 &&
            fighter.action_data[0] <= static_cast<short>(crouching ? 13 : 10)) {
            ScatterShot(fighter, crouching, airborne);
        }
        if (fighter.sequence == 1 && fighter.action_data[0] % 3 == 1 &&
            fighter.action_data[0] <= static_cast<short>(crouching ? 19 : 16)) {
            ScatterShot(fighter, crouching, airborne);
        }
        ++fighter.action_data[0];
    }
}

__forceinline void StartScatter(Suwako& fighter, bool crouching, bool airborne) {
    if (!airborne) {
        if (crouching) {
            fighter.TrackOpponent(30, -30);
        } else {
            fighter.TrackOpponent(20, -20);
        }
    }
    fighter.action_data[0] = 1;
    fighter.SpendSpirit(200, 45);
    if (airborne) {
        fighter.TrackOpponent(50, -20);
    }
    fighter.GainCardGauge(30);
}

__forceinline void ShotLift(Suwako& fighter) {
    fighter.speed.x = 2;
    fighter.speed.y = 8.5f;
    fighter.gravity.y = 0.4f;
}

// The first charge stage is immediate, the second starts after 30 ticks.
// A release between the two stages still has a minimum hold of 15 ticks.
__forceinline void SpendShot(Suwako& fighter) {
    fighter.PlayCharacterSound(1);
    fighter.collision = AttackObject::kHitContact;
    fighter.SpendSpirit(200, 45);
    fighter.GainCardGauge(30);
}

__forceinline void HeavyShot(Suwako& fighter, float maximum, float minimum, bool fixed = false) {
    fighter.TrackOpponent(maximum, minimum);
    float params[4] = {fighter.aim_angle, 17.5f, 0, fixed ? 1.0f : fighter.action_data[0]};
    ShotAtAnchor(fighter, 801, params, 4);
}

__forceinline void FireGroundShot(Suwako& fighter, bool charged) {
    fighter.collision = AttackObject::kHitContact;
    fighter.SpendSpirit(200, 60);
    fighter.GainCardGauge(50);
    float params[4] = {0, charged ? 30.0f : 15.0f, 0, charged ? 1.0f : 0.0f};
    ShotAtAnchor(fighter, 805, params, 4);
}

__forceinline void RandomHeavyShot(Suwako& fighter, float* params, bool first) {
    params[0] = static_cast<float>(RandomRange(30));
    params[0] = -20 - params[0];
    params[1] = static_cast<float>(RandomRange(100)) * 0.1f + 20;
    if (first) {
        params[2] = 1;
    }
    ShotAtAnchor(fighter, 809, params, 3);
}

__forceinline void StreamShots(Suwako& fighter) {
    if (fighter.action_data[0] >= 1 && fighter.action_data[0] <= 19) {
        if (fighter.action_data[0] % 2 == 1) {
            float params[3] = {fighter.aim_angle + 5 - static_cast<float>(RandomRange(11)), 25, 0};
            ShotAtAnchor(fighter, 808, params, 3);
        }
        ++fighter.action_data[0];
    }
}

__forceinline void SpawnSplashPair(Suwako& fighter, float* params, float angle, float speed) {
    params[0] = angle;
    params[1] = speed;
    fighter.Spawn(807, fighter.position.x, fighter.position.y, fighter.direction, 1, params, 3);
    fighter.Spawn(807, fighter.position.x, fighter.position.y, -fighter.direction, 1, params, 3);
}

} // namespace suwako_update
