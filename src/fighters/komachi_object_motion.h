#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/komachi.h"
#include "fighters/object_motion.h"
#include "fighters/object_setup.h"

namespace komachi_objects {

typedef KomachiObject Object;

using ObjectMotion::AdvanceLifetime;
using ObjectMotion::Move;

__forceinline bool Entered(const Object& object, short sequence) {
    return !object.sequence_time && !object.frame_time && !object.frame &&
           object.sequence == sequence;
}

__forceinline bool Outside(const Object& object, float border) {
    return object.position.x > kStageWidth + border || object.position.x < -border ||
           object.position.y > 960 + border || object.position.y < -border;
}

__forceinline bool Fade(Object& object, unsigned char amount) {
    if (object.channels.alpha >= amount) {
        object.channels.alpha -= amount;
        return true;
    }
    --object.lifetime;
    return false;
}

__forceinline bool FadeBeforeZero(Object& object, unsigned char amount) {
    if (object.channels.alpha <= amount) {
        --object.lifetime;
        return false;
    }
    object.channels.alpha -= amount;
    return true;
}

__forceinline void DeflectCoin(Object& object) {
    object.fighter->PlayCharacterSound(3);
    object.speed.x *= -0.5f;
    object.speed.y = ObjectSetup::RandomStep(25, 0.1f) + 5;
    object.sequence_time = 0;
    object.NextFrame();
}

__forceinline void SpiritWave(Object& object) {
    ObjectSetup::StartMotion(object);
    object.action_values[0] += object.speed.x * object.direction;
    object.action_values[1] += object.speed.y;
    object.action_values[2] = Sin(static_cast<float>(object.sequence_time * 4)) *
                              static_cast<float>(object.sequence_time * 0.75f);
    object.position.x = object.action_values[0] + Cos(object.direction * (-object.parameters[0] - 90)) *
                        object.action_values[2];
    object.position.y = object.action_values[1] + Sin(object.direction * (-object.parameters[0] - 90)) *
                        object.action_values[2];
}

__forceinline void SpiritShards(Object& object, short id, float* args, float sequence = 1) {
    for (float i = 0; i < 8; ++i) {
        args[0] = RandomRange(40) + i * 45;
        args[1] = RandomRange(50) * 0.01f + 5;
        args[2] = sequence;
        object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void ScatterSpirit(Object& object) {
    float args[3];
    SpiritShards(object, 801, args);
    args[0] = object.speed.x;
    args[1] = object.speed.y;
    args[2] = 4;
    object.Spawn(826, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline bool SpiritSpark(Object& object) {
    if (object.sequence_time >= object.action_data[0] && !Fade(object, 10)) {
        return false;
    }
    object.scale.y = object.scale.x *= 0.995f;
    object.action_values[0] += 0.25f;
    object.parameters[0] -= 0.2f;
    if (object.parameters[0] < 0.2f) {
        object.parameters[0] = 0.2f;
    }
    ObjectSetup::StartMotion(object);
    object.speed.y += object.action_values[0];
    Move(object);
    return true;
}

} // namespace komachi_objects
