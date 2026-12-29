#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/meirin.h"

namespace meirin_update {

using namespace action_update;

__forceinline void CheckCharge(Meirin& fighter, int button) {
    if (!fighter.input.buttons[button]) {
        fighter.charging = 0;
    }
}

__forceinline void ResetContact(Meirin& fighter) {
    fighter.collision_limit = 1;
    fighter.collision = AttackObject::kNoContact;
}

__forceinline void EmitAtFrame(Meirin& fighter, short id, float (&parameters)[3]) {
    fighter.Spawn(id, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                  fighter.position.y - fighter.attack_frame->effect_y,
                  fighter.direction, 1, parameters, 3);
}

__forceinline void SpawnAtEffectPoint(Meirin& fighter, short id, float pattern) {
    float parameters[] = {0, 0, pattern};
    EmitAtFrame(fighter, id, parameters);
}

__forceinline void ImpactRay(Meirin& fighter, float (&parameters)[3]) {
    fighter.Spawn(855, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                  fighter.position.y - fighter.attack_frame->effect_y, fighter.direction,
                  1 - 2 * (Sin(parameters[0]) >= 0), parameters, 3);
}

} // namespace meirin_update
