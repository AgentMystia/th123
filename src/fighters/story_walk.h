#pragma once

#include "fighters/story_input.h"

namespace story {

__forceinline void Walk(CharacterEx& fighter, bool forward, float speed,
                        unsigned int range, short minimum) {
    if (forward) {
        fighter.SetAction(705);
        fighter.story_walk_speed[0] = speed;
    } else {
        fighter.SetAction(706);
        fighter.story_walk_speed[1] = -speed;
    }
    fighter.counters[kTimer] = static_cast<short>(RandomRange(range) + minimum);
}

} // namespace story
