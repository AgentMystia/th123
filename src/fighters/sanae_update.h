#pragma once

#include "core/math.h"
#include "fighters/action_update.h"
#include "fighters/sanae.h"

namespace sanae_update {

using namespace action_update;

__forceinline bool LandSkill(Sanae& fighter, short landing) {
    if (fighter.sequence == landing) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(landing);
            return true;
        }
    }
    return false;
}

// Place the emitted object at a polar offset from the current frame's
// effect anchor. Its first two parameters also retain that angle and radius.
__forceinline void AnchorOrbit(Sanae& fighter, short action, float (&parameters)[3]) {
    fighter.Spawn(action,
                  fighter.position.x +
                      (fighter.attack_frame->effect_x + Cos(-parameters[0]) * parameters[1]) *
                          fighter.direction,
                  fighter.position.y - fighter.attack_frame->effect_y +
                      Sin(-parameters[0]) * parameters[1],
                  fighter.direction, 1, parameters, 3);
}

} // namespace sanae_update
