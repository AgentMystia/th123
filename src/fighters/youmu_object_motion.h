#pragma once

#include "fighters/object_motion.h"
#include "fighters/youmu.h"

// Motion and fading shared by the normal, companion and story actions.
namespace youmu_objects {

typedef YoumuObject Object;

using ObjectMotion::AdvanceLifetime;
using ObjectMotion::Move;
using ObjectMotion::Retire;

__forceinline void DampenSpin(float& turn, Object& object, float damping) {
    object.rotation.z += turn;
    turn *= damping;
}

__forceinline void Stretch(float& growth, Object& object) {
    object.scale.y += growth;
    growth *= 0.95f;
}

__forceinline void MovePolar(Object& object) {
    object.SetVelocity(object.parameters[0], object.parameters[1]);
    Move(object);
}

__forceinline bool OutsideStage(Object& object) {
    return object.position.x > 1380 || object.position.x < -100 ||
           object.position.y > 1200 || object.position.y < -120;
}

// Preserve the blue channel while dimming red and green.
__forceinline bool FadeBlue(Object& object, unsigned char step) {
    if (object.channels.alpha < step)
        return false;
    object.channels.alpha -= step;
    object.channels.green -= step;
    object.channels.red -= step;
    return true;
}

__forceinline bool AtStart(const Object& object, short sequence) {
    return object.sequence_time == 0 && object.frame_time == 0 &&
           object.frame == 0 && object.sequence == sequence;
}

// At equality, subtract the full step. The resulting alpha of zero is
// allowed to reach Advance before the next fade retires the object.
__forceinline bool Fade(Object& object, unsigned char step) {
    if (object.channels.alpha >= step) {
        object.channels.alpha -= step;
        return true;
    }
    Retire(object);
    return false;
}

__forceinline void SpawnAtCenter(Object& object, short id, const float (&args)[3]) {
    object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
}

} // namespace youmu_objects
