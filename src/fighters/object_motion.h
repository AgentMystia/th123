#pragma once

#include "fighters/character_object.h"

namespace ObjectMotion {

// Keep the read and write together. The same operation updates the sprite's
// spin and the expanding counter scale.
__forceinline float Accumulate(float& current, const float& change) {
    current += change;
    return current;
}

__forceinline void Move(CharacterObjectExBase& object) {
    object.position.x += object.direction * object.speed.x;
    object.position.y += object.speed.y;
}

__forceinline void AdvanceLifetime(CharacterObjectExBase& object) {
    if (object.Advance()) {
        --object.lifetime;
    }
}

} // namespace ObjectMotion
