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

// Some callbacks decrease the counter in more than one branch of the same
// update. Preserve each decrement even after the counter reaches zero.
__forceinline void Retire(CObjectBase& object) {
    --object.lifetime;
}

__forceinline void AdvanceLifetime(CharacterObjectExBase& object) {
    if (object.Advance()) {
        --object.lifetime;
    }
}

} // namespace ObjectMotion
