#pragma once

#include "fighters/suwako.h"
#include "fighters/object_motion.h"
#include "fighters/object_setup.h"
#include "battle/environment.h"
#include "core/math.h"
#include <math.h>

namespace suwako_objects {

typedef SuwakoObject Object;
using ObjectMotion::AdvanceLifetime;
using ObjectMotion::Move;
using ObjectMotion::Retire;
using ObjectSetup::StartMotion;

__forceinline bool Fade(Object& object, int step) {
    if (object.channels.alpha < step) {
        return false;
    }
    object.channels.alpha -= step;
    return true;
}

__forceinline void Grow(Object& object, float step) {
    object.scale.y = object.scale.x += step;
}

__forceinline bool EnteredSequence(const Object& object, short sequence) {
    return !object.sequence_time && !object.frame_time && !object.frame && object.sequence == sequence;
}

__forceinline bool EnteredFrame(const Object& object, short frame) {
    return !object.frame_time && object.frame == frame;
}

__forceinline bool FadeToBlue(Object& object, int step) {
    if (!Fade(object, step)) {
        return false;
    }
    object.channels.green -= step;
    object.channels.red -= step;
    return true;
}

__forceinline bool FallingFlake(Object& object, float gravity, const float& spin) {
    object.speed.y -= gravity;
    object.rotation.z += spin;
    return Fade(object, 10);
}

__forceinline void MoveShallow(Object& object) {
    object.position.x += object.direction * object.speed.x;
    object.position.y += object.speed.y * 0.25f;
}

__forceinline void FollowOffset(Object& object, int x, int y) {
    object.position.x = object.fighter->position.x + object.direction * x;
    object.position.y = object.fighter->position.y + y;
}

}  // namespace suwako_objects
