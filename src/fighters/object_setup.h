#pragma once

#include "core/random.h"
#include "fighters/character_object.h"

// The action scripts receive raw parameter arrays of varying lengths. These
// helpers are called only for actions that supply the slots they use.
namespace ObjectSetup {

__forceinline void ResetActionState(CharacterObject& object) {
    object.speed.y = object.speed.x = 0;
    object.action_values[4] = object.action_values[3] = object.action_values[2] =
        object.action_values[1] = object.action_values[0] = 0;
    object.graze_count = 0;
    object.cancel_count = 0;
    object.collision_limit = 0;
    object.counter_damage_scale = 1;
    object.action_data[4] = object.action_data[3] = object.action_data[2] =
        object.action_data[1] = object.action_data[0] = 0;
    object.forced_counters = 0;
}

__forceinline void SelectSequence(CharacterObject& object) {
    object.SetSequence(static_cast<short>(object.parameters[2]));
}

__forceinline void StartMotion(CharacterObject& object) {
    object.SetVelocity(object.parameters[0], object.parameters[1]);
}

// Use this only when the single-precision rounding precedes an offset.
__forceinline float RandomStep(unsigned int count, float step) {
    return static_cast<float>(RandomRange(count) * step);
}

} // namespace ObjectSetup
