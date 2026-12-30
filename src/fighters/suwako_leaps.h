#pragma once

#include <math.h>

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/suwako_shots.h"

namespace suwako_update {

using namespace action_update;

__forceinline void EmitRadialShot(Suwako& fighter, float* params) {
    fighter.Spawn(817,
                  fighter.position.x +
                      fighter.direction * (fighter.attack_frame->effect_x + Cos(-params[0]) * 100),
                  fighter.position.y - fighter.attack_frame->effect_y + Sin(-params[0]) * 100,
                  fighter.direction, 1, params, 4);
}

__forceinline void LeapImpact(Suwako& fighter, short landing) {
    fighter.position.y = fighter.GroundHeight();
    fighter.Stop();
    fighter.SetSequence(landing);
    float params[3] = {0, 0, 0};
    if (fighter.skill_levels[2] >= 1) {
        params[2] = 6;
    }
    if (fighter.skill_levels[2] >= 3) {
        params[2] = 5;
    }
    fighter.Spawn(820, fighter.position.x, fighter.position.y, fighter.direction, -1, params, 3);
    fighter.PlayCharacterSound(41);
    fighter.ShakeCamera(8);
}

__forceinline void StartLeap(Suwako& fighter, float x, float y) {
    fighter.PlayCharacterSound(40);
    fighter.GainCardGauge(50);
    fighter.SpendSpirit(200, 120);
    fighter.speed.x = x;
    fighter.speed.y = y;
    fighter.gravity.y = 0.75f;
}

__forceinline void Leap(Suwako& fighter, bool airborne, float speed) {
    if ((!airborne && fighter.sequence == 0) ||
        fighter.sequence == static_cast<short>(airborne ? 2 : 3) ||
        fighter.sequence == static_cast<short>(airborne ? 4 : 5)) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == static_cast<short>(airborne ? 3 : 4)) {
        fighter.position.y = fighter.GroundHeight();
    }
    if (fighter.sequence == static_cast<short>(airborne ? 0 : 1) ||
        fighter.sequence == static_cast<short>(airborne ? 1 : 2)) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.collision = AttackObject::kHitContact;
            if (airborne && fighter.sequence == 0) {
                fighter.position.y = fighter.GroundHeight();
                fighter.Stop();
                fighter.SetSequence(5);
                return;
            }
            LeapImpact(fighter, airborne ? 2 : 3);
            return;
        }
    }
    fighter.skill_index = 2;
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (airborne) {
        if (!fighter.sequence) {
            if (fighter.frame == 1 && fighter.skill_levels[2] >= 1 && fighter.frame_time >= 4) {
                fighter.NextFrame();
            }
            if (EnteredFrame(fighter, 2)) {
                StartLeap(fighter, speed, 5);
            }
        }
    } else if (EnteredSequence(fighter, 1)) {
        StartLeap(fighter, speed, 7.5f);
    }
    if (EnteredSequence(fighter, airborne ? 3 : 4)) {
        fighter.speed.x = 10;
    }
    if (EnteredSequence(fighter, airborne ? 4 : 5)) {
        fighter.Stop();
    }
    if (airborne && EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kIdle);
    }
}

__forceinline void LeapParticles(Suwako& fighter, bool airborne) {
    float params[3];
    const int count = fighter.skill_levels[6] + 6;
    for (int i = 0; i < count; ++i) {
        params[0] = static_cast<float>(RandomRange(360));
        params[1] = static_cast<float>(RandomRange(125));
        params[1] += 75;
        params[2] = static_cast<float>(RandomRange(100) >= 50);
        if (airborne) {
            params[2] += 4;
        }
        if (airborne) {
            fighter.Spawn(821, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                          fighter.GroundHeight(), fighter.direction, 1, params, 3);
        } else {
            fighter.Spawn(821, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                          fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1,
                          params, 3);
        }
    }
    for (float i = 0; i < 12; ++i) {
        params[0] = RandomRange(10);
        params[0] += i * 30 - 70;
        params[1] = static_cast<float>(RandomRange(20));
        params[1] += 10;
        params[2] = 2;
        if (airborne) {
            fighter.Spawn(989, fighter.position.x, fighter.GroundHeight(), fighter.direction,
                          1 - 2 * (Sin(params[0]) > 0), params, 3);
        } else {
            fighter.Spawn(989, fighter.position.x, fighter.position.y, fighter.direction,
                          1 - 2 * (Sin(params[0]) > 0), params, 3);
        }
    }
}

__forceinline void SpringAnimation(Suwako& fighter, bool airborne, bool heavy) {
    const short landing = airborne ? 3 : 4;
    AdvanceOrIdle(fighter);
    if (!airborne && !fighter.sequence && EnteredFrame(fighter, 3)) {
        LeapParticles(fighter, false);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(40);
        if (airborne) {
            LeapParticles(fighter, true);
        } else {
            fighter.speed.y = heavy ? 17.5f : 15.0f;
            fighter.gravity.y = heavy ? 0.5f : 0.65f;
        }
    }
    if (fighter.sequence == static_cast<short>(airborne ? 2 : 3) && EnteredFrame(fighter, 1)) {
        fighter.PlayCharacterSound(42);
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 120);
        fighter.collision = AttackObject::kHitContact;
        fighter.speed.x = -5;
        fighter.speed.y = 7.5f;
        fighter.gravity.y = 0.5f;
    }
    if (EnteredSequence(fighter, landing)) {
        fighter.SetAction(Character::kFalling);
    }
}

__forceinline void RushParticle(Suwako& fighter, bool burst) {
    float params[4];
    params[0] = static_cast<float>(RandomRange(360));
    params[1] = static_cast<float>(RandomRange(burst ? 80 : 30)) * 0.1f + 4;
    params[2] = static_cast<float>(RandomRange(100) >= 50) + 6;
    params[3] = burst ? 1.0f : 0.3f;
    fighter.Spawn(822, fighter.position.x + 25 - static_cast<float>(RandomRange(50)),
                  fighter.position.y + 75 + static_cast<float>(RandomRange(50)), fighter.direction, 1,
                  params, 4);
}

__forceinline void AirRushStart(Suwako& fighter, short ground_action) {
    fighter.skill_index = 10;
    if (!fighter.sequence && fighter.sequence_time % 3 == 0) {
        RushParticle(fighter, false);
    }
    if (fighter.Advance()) {
        for (int i = 0; i < 12; ++i) {
            RushParticle(fighter, true);
        }
        fighter.ShakeCamera(10);
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        fighter.SetAction(ground_action);
    }
    if (EnteredFrame(fighter, 1)) {
        fighter.PlayCharacterSound(5);
        fighter.ShakeCamera(6);
    }
}

} // namespace suwako_update
