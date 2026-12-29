#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/spell_update.h"

// Namazu and Yuyuko share the petal patterns and the spell landings.
// They start the time stop differently and use separate timing for some casts.
namespace butterfly_update {

using namespace action_update;

__forceinline void MirrorPetal(CharacterEx& fighter, short id, float* args, float angle,
                               float speed, float pose, bool mirror, bool repeat) {
    args[0] = angle;
    args[1] = repeat ? fighter.action_values[1] + speed : speed;
    args[2] = pose;
    if (mirror) {
        fighter.Spawn(id, fighter.position.x - Cos(-args[0]) * 100 * fighter.direction,
                      fighter.position.y + Sin(-args[0]) * 100 + 100, -fighter.direction,
                      1, args, 3);
    } else {
        fighter.Spawn(id, fighter.position.x + Cos(-args[0]) * 100 * fighter.direction,
                      fighter.position.y + Sin(-args[0]) * 100 + 100, fighter.direction,
                      1, args, 3);
    }
}

__forceinline void PetalCircle(CharacterEx& fighter, short id, bool repeat) {
    for (float i = 0; i < 12; ++i) {
        float args[3];
        MirrorPetal(fighter, id, args, i * 30, 4, 0, false, repeat);
        MirrorPetal(fighter, id, args, i * 30, 4, 0, true, repeat);
        MirrorPetal(fighter, id, args, i * 30 + 15, 7, 2, false, repeat);
        MirrorPetal(fighter, id, args, i * 30 + 15, 7, 2, true, repeat);
    }
    fighter.PlayCharacterSound(50);
}

__forceinline bool LandSpell(CharacterEx& fighter, short landing, bool stop_first) {
    fighter.speed.y -= fighter.gravity.y;
    if (!fighter.IsLanding()) {
        return false;
    }
    if (stop_first) {
        fighter.Stop();
        fighter.position.y = fighter.GroundHeight();
        fighter.SetSequence(landing);
    } else {
        fighter.SetSequence(landing);
        fighter.Stop();
        fighter.position.y = fighter.GroundHeight();
    }
    return true;
}

} // namespace butterfly_update
