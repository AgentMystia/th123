#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/butterfly_attacks.h"
#include "fighters/yuyuko.h"

namespace yuyuko_update {

using namespace action_update;
using namespace butterfly_update;

// The two calls in each pair share their origin. The second is pose zero.
__forceinline void EmitArc(Yuyuko& fighter, int interval, int last, bool reverse) {
    if (!(fighter.action_data[1] % interval) && fighter.action_data[2] <= last) {
        fighter.PlayCharacterSound(2);
        fighter.collision = AttackObject::kHitContact;
        fighter.GainCardGauge(10);
        float args[3];
        if (reverse) {
            args[0] = static_cast<float>((fighter.action_data[2] + 12) * 10);
        } else {
            args[0] = static_cast<float>((last == 5 ? -135 : -125) - fighter.action_data[2] * 10);
        }
        args[1] = 8;
        args[2] = 1;
        fighter.Spawn(801, fighter.position.x + fighter.direction * 57,
                      fighter.position.y + 200, fighter.direction, 1, args, 3);
        args[0] = 0;
        args[1] = 0;
        args[2] = 0;
        fighter.Spawn(801, fighter.position.x + fighter.direction * 57,
                      fighter.position.y + 200, fighter.direction, 1, args, 3);
        ++fighter.action_data[2];
    }
    ++fighter.action_data[1];
}

} // namespace yuyuko_update
