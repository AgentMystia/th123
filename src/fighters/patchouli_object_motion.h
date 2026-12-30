#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/object_motion.h"
#include "fighters/object_setup.h"
#include "fighters/patchouli.h"

namespace patchouli_objects {

typedef PatchouliObject Object;

using ObjectMotion::AdvanceLifetime;
using ObjectMotion::Move;
using ObjectSetup::RandomStep;
using ObjectSetup::StartMotion;

__forceinline bool EnteredFrame(const Object& object, short frame) {
    return !object.frame_time && object.frame == frame;
}

__forceinline bool Entered(const Object& object, short sequence) {
    return !object.sequence_time && EnteredFrame(object, 0) && object.sequence == sequence;
}

__forceinline bool Outside(const Object& object, float top, float bottom) {
    return object.position.x > kStageWidth + 100 || object.position.x < -100 ||
           object.position.y > top || object.position.y < bottom;
}

__forceinline bool Fade(Object& object, int step) {
    if (object.channels.alpha >= step) {
        object.channels.alpha -= step;
        return true;
    }
    --object.lifetime;
    return false;
}

__forceinline bool FadeToRed(Object& object, int step) {
    if (object.channels.alpha >= step) {
        object.channels.alpha -= step;
        object.channels.green -= step;
        object.channels.blue -= step;
        return true;
    }
    --object.lifetime;
    return false;
}

__forceinline bool ClearFade(Object& object, int step) {
    if (object.channels.alpha >= step) {
        object.channels.alpha -= step;
        return true;
    }
    object.channels.alpha = 0;
    --object.lifetime;
    return false;
}

__forceinline void Cooldown(Object& object, int slot, int duration) {
    if (++object.action_data[slot] >= duration) {
        object.action_data[slot] = 0;
        object.collision = AttackObject::kNoContact;
    }
}

__forceinline void ShotContact(Object& object) {
    if (object.collision) {
        if (object.collision == AttackObject::kClashLost) {
            object.collision_limit = 0;
        }
        Cooldown(object, 0, 5);
    }
}

__forceinline void Decelerate(Object& object, float step, float minimum) {
    object.parameters[1] -= step;
    if (object.parameters[1] < minimum) {
        object.parameters[1] = minimum;
    }
}

__forceinline void Rise(Object& object, float cap) {
    object.speed.x -= 0.25f;
    if (object.speed.x < 1) {
        object.speed.x = 1;
    }
    object.speed.y += 0.2f;
    if (object.speed.y > cap) {
        object.speed.y = cap;
    }
}

__forceinline void ScatterShot(Object& object) {
    object.speed.y = object.speed.x = 0;
    object.SetFrame(2);
    object.ClearTrail();
    for (int i = 0; i < 6; ++i) {
        float args[] = {static_cast<float>(RandomRange(360)), RandomStep(70, 0.1f) + 8, 1};
        object.Spawn(800, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void EndShot(Object& object) {
    object.speed.y = object.speed.x = 0;
    object.SetSequence(3);
    float args[] = {0, 0, 4};
    object.Spawn(801, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void Ember(Object& object, unsigned int speed) {
    float args[] = {static_cast<float>(RandomRange(360)), RandomRange(speed) + static_cast<float>(speed), 10};
    object.Spawn(801, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void Burst(Object& object) {
    float args[3];
    args[2] = 10;
    for (int i = 0; i < 8; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(8) + 8.0f;
        object.Spawn(801, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    object.action_data[0] = 1;
    object.collision_limit = 0;
}

__forceinline void FallingShot(Object& object) {
    if (object.sequence_time % 4 == 0) {
        object.rotation.z = static_cast<float>(RandomRange(360));
    }
    object.scale.y = object.scale.x = RandomRange(20) * 0.01f + 0.9f;
    object.speed.y -= object.gravity.y;
    if (object.speed.y <= 0 && object.position.y <= object.GroundHeight()) {
        if (object.position.y - object.GroundHeight() <= 10) {
            object.speed.y = 0;
            object.speed.x = 3;
            object.position.y = object.GroundHeight();
        } else {
            object.action_data[0] = 1;
            object.collision_limit = 0;
            object.speed.x = 0;
            object.speed.y = 0;
            object.gravity.y = 0;
        }
    }
}

} // namespace patchouli_objects
