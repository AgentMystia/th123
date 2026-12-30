#pragma once

#include "fighters/alice.h"
#include "fighters/object_motion.h"
#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"

#include <cmath>

extern "C" __declspec(noinline) float __cdecl sqrtf(float);

namespace alice_objects {

typedef AliceObject Object;

using ObjectMotion::Move;
using ObjectMotion::Retire;
using ObjectMotion::AdvanceLifetime;

__forceinline bool EnteredSequence(const Object& object, short sequence) {
    return !object.sequence_time && !object.frame_time && !object.frame && object.sequence == sequence;
}

__forceinline bool EnteredFrame(const Object& object, short frame) {
    return !object.frame_time && object.frame == frame;
}

__forceinline bool Hit(const Object& object) {
    return object.fighter->action > 49 && object.fighter->action < 150;
}

__forceinline bool Fade(Object& object, int step) {
    if (object.channels.alpha < step) {
        return false;
    }
    object.channels.alpha -= step;
    return true;
}

__forceinline void StartMotion(Object& object) {
    object.SetVelocity(object.parameters[0], object.parameters[1]);
}

// Returning dolls move in world coordinates and face their owner.
__forceinline void FaceOwner(Object& object) {
    if (object.position.x - object.fighter->position.x > 0) {
        object.direction = -1;
    }
    if (object.position.x - object.fighter->position.x < 0) {
        object.direction = 1;
    }
}

__forceinline void StartReturn(Object& object) {
    object.layer = -1;
    FaceOwner(object);
    object.action_values[0] = 0;
}

__forceinline void Recall(Object& object, short sequence) {
    object.SetSequence(sequence);
    StartReturn(object);
}

__forceinline void Translate(Object& object) {
    object.position.x += object.speed.x;
    object.position.y += object.speed.y;
}

__forceinline void FollowOwner(Object& object) {
    object.position.x = object.fighter->position.x +
                        object.direction * (object.parameters[0] + object.action_values[0]);
    object.position.y = object.fighter->position.y + (object.parameters[1] + object.action_values[1]);
}

__forceinline void ApproachOffset(Object& object) {
    object.action_values[0] += object.speed.x;
    object.action_values[1] += object.speed.y;
    object.speed.x *= 0.75f;
    object.speed.y *= 0.75f;
}

__forceinline bool Fall(Object& object, int step = 20) {
    if (object.speed.x > 5) {
        object.speed.x = 5;
    }
    if (object.speed.x < -5) {
        object.speed.x = -5;
    }
    if (object.speed.y > 5) {
        object.speed.y = 5;
    }
    if (object.speed.y < -5) {
        object.speed.y = -5;
    }
    object.speed.y -= 0.5f;
    Translate(object);
    object.rotation.z += 15;
    return Fade(object, step);
}

__forceinline void FollowParent(Object& object) {
    object.position.x = object.linked_parent->position.x;
    object.position.y = object.linked_parent->position.y;
}

__forceinline void Aim(Object& object) {
    object.action_values[2] = -Atan2(object.opponent->position.y + 100 - object.position.y,
                                      object.direction * (object.opponent->position.x - object.position.x));
}

} // namespace alice_objects
