#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/suwako.h"

namespace suwako_update {

using namespace action_update;

__forceinline void SpawnImpact(Suwako& fighter, float variant) {
    float params[3] = {0, 0, variant};
    fighter.Spawn(989, fighter.position.x, fighter.position.y, fighter.direction, 1, params, 3);
}

__forceinline void RisingStrike(Suwako& fighter) {
    if (fighter.sequence == 0 || fighter.sequence == 3 || fighter.sequence == 4 ||
        fighter.sequence == 7) {
        fighter.CheckLedge();
    }
    if (!fighter.input.buttons[0]) {
        fighter.charging = 0;
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 0 && EnteredFrame(fighter, 3) && fighter.charging) {
        fighter.CreateEffect(62, fighter.position.x - 30 * fighter.direction, fighter.position.y + 20,
                             fighter.direction, 1);
        fighter.SetSequence(4);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = 4;
        fighter.speed.y = 12.5f;
        fighter.gravity.y = 0.75f;
        fighter.PlayCommonSound(29);
        SpawnImpact(fighter, 5);
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.speed.x = 5;
        fighter.speed.y = 14.5f;
        fighter.gravity.y = 0.75f;
        fighter.PlayCommonSound(29);
        SpawnImpact(fighter, 6);
    }
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(3);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    if (fighter.sequence == 5 || fighter.sequence == 6) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(7);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
        }
    }
}

__forceinline void BurrowStrike(Suwako& fighter) {
    fighter.CheckLedge();
    if (fighter.action_data[0] > 0) {
        if (fighter.action_data[0] % 3 == 1 && fighter.action_data[0] <= 7) {
            float params[3] = {0, fighter.action_data[0] * 35.0f, 9};
            fighter.Spawn(989, fighter.position.x + static_cast<float>(fighter.direction) * params[1],
                          fighter.position.y, fighter.direction, 1, params, 3);
            fighter.Spawn(989, fighter.position.x - static_cast<float>(fighter.direction) * params[1],
                          fighter.position.y, -fighter.direction, 1, params, 3);
        }
        ++fighter.action_data[0];
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kCrouching);
    }
    if (fighter.sequence == 0 && EnteredFrame(fighter, 5)) {
        float params[4] = {75, 0, 8, 1};
        fighter.Spawn(989, fighter.position.x + fighter.direction * 75.0f, fighter.position.y + 10,
                      fighter.direction, -2, params, 4);
        fighter.PlayCharacterSound(11);
        params[0] = 0;
        params[1] = 0;
        params[2] = 7;
        fighter.Spawn(989, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1, params,
                      3);
    }
}

__forceinline void RepeatAirHit(Suwako& fighter) {
    if (!fighter.frame_time &&
        (fighter.frame == 4 || fighter.frame == 6 || fighter.frame == 8 || fighter.frame == 10)) {
        fighter.PlayCommonSound(27);
        fighter.collision = AttackObject::kNoContact;
    }
}

__forceinline void SpawnSpray(Suwako& fighter, float base_speed) {
    float params[3] = {static_cast<float>(RandomRange(360)),
                       static_cast<float>(RandomRange(40)) * 0.1f + base_speed, 14};
    fighter.Spawn(989, fighter.position.x + 25 - static_cast<float>(RandomRange(50)),
                  fighter.position.y + 75 + static_cast<float>(RandomRange(50)), fighter.direction, 1,
                  params, 3);
}

__forceinline void SurfaceStrike(Suwako& fighter) {
    if ((fighter.sequence == 1 && fighter.frame >= 6) || fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(3);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    if (!fighter.sequence && fighter.sequence_time % 5 == 0) {
        SpawnSpray(fighter, 4);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = 0;
    }
    AdvanceOrFall(fighter);
    if (EnteredSequence(fighter, 1)) {
        for (int i = 0; i < 12; ++i) {
            SpawnSpray(fighter, 8);
        }
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        fighter.speed.x = -100;
        return;
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 5)) {
            fighter.PlayCharacterSound(8);
            SpawnImpact(fighter, 20);
        }
        if (EnteredFrame(fighter, 6)) {
            fighter.speed.x = 12.5f;
            fighter.speed.y = 8;
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void ForwardLeafStrike(Suwako& fighter) {
    if (fighter.speed.x > 0) {
        BrakeForward(fighter, 0.5f);
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kCrouching);
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 6)) {
            fighter.PlayCharacterSound(11);
            float params[3] = {0, 0, 7};
            fighter.Spawn(989, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                          fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1,
                          params, 3);
            params[0] = 0;
            params[1] = 0;
            params[2] = 16;
            fighter.Spawn(989, fighter.position.x, fighter.position.y, fighter.direction, 1, params, 3);
            for (float i = 0; i < 10; ++i) {
                params[0] = static_cast<float>(RandomRange(10));
                params[0] += i * 36;
                params[1] = static_cast<float>(RandomRange(5));
                params[1] += 20;
                params[2] = 2;
                fighter.Spawn(989, fighter.position.x, fighter.position.y, fighter.direction,
                              1 - 2 * (Sin(params[0]) > 0), params, 3);
            }
        }
        if (EnteredFrame(fighter, 7)) {
            fighter.speed.x = 25;
        }
        if (EnteredFrame(fighter, 10)) {
            fighter.speed.x = 6;
        }
    }
}

} // namespace suwako_update
