#pragma once

#include "core/math.h"
#include "fighters/action_update.h"
#include "fighters/marisa.h"

namespace marisa_update {

using namespace action_update;

__forceinline void Aim(Marisa& fighter, short low, short high) {
    fighter.action_data[2] = -static_cast<short>(
        Atan2(fighter.opponent->position.y - fighter.position.y,
              (fighter.opponent->position.x - fighter.position.x) * fighter.direction));
    if (fighter.action_data[2] < low) {
        fighter.action_data[2] = low;
    }
    if (fighter.action_data[2] > high) {
        fighter.action_data[2] = high;
    }
}

} // namespace marisa_update
