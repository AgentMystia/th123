#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/object_motion.h"
#include "fighters/object_setup.h"
#include "fighters/yukari.h"

namespace yukari_objects {

typedef YukariObject Object;

using ObjectMotion::AdvanceLifetime;
using ObjectMotion::Move;
using ObjectSetup::RandomStep;
using ObjectSetup::StartMotion;

__forceinline bool Entered(const Object& object, short sequence) {
    return !object.sequence_time && !object.frame_time && !object.frame && object.sequence == sequence;
}

__forceinline bool Fade(Object& object, int step) {
    if (object.channels.alpha >= step) {
        object.channels.alpha -= step;
        return true;
    }
    --object.lifetime;
    return false;
}

__forceinline bool Outside(const Object& object, float top, float bottom) {
    return object.position.x > kStageWidth + 100 || object.position.x < -100 ||
           object.position.y > top || object.position.y < bottom;
}

__forceinline void NeedleVolley(Object& object) {
    if (object.action_data[1] % 3 == 0 && object.action_data[2] < 5) {
        for (int angle = 0; angle < 45; angle += 15) {
            float offset = object.action_values[2] - 20 + object.action_data[2] * 10 + angle - 15;
            float args[] = {offset + object.parameters[0], 10, 0};
            object.Spawn(800, object.position.x + 0, object.position.y, object.direction, 1, args, 3);
        }
        object.fighter->GainCardGauge(10);
        object.fighter->PlayCharacterSound(2);
        ++object.action_data[2];
    }
    ++object.action_data[1];
}

__forceinline void BlueTrail(Object& object) {
    if (!object.sequence_time) {
        object.SetTrail(991, 5, 20, 1, kBlendAdd);
    }
}

__forceinline bool FadeToBlue(Object& object, int step) {
    if (object.channels.alpha >= step) {
        object.channels.alpha -= step;
        object.channels.red -= step;
        object.channels.green -= step;
        return true;
    }
    --object.lifetime;
    return false;
}

} // namespace yukari_objects
