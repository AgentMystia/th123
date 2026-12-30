#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/object_motion.h"
#include "fighters/object_setup.h"
#include "fighters/reimu.h"

namespace reimu_objects {

typedef ReimuObject Object;

using ObjectMotion::AdvanceLifetime;
using ObjectMotion::Move;
using ObjectMotion::Retire;
using ObjectSetup::StartMotion;

__forceinline bool FirstTick(const Object& object) {
    return !object.sequence_time && !object.frame_time && !object.frame;
}

__forceinline bool Entered(const Object& object, short sequence) {
    return FirstTick(object) && object.sequence == sequence;
}

__forceinline void FinishAt(Object& object, short sequence) {
    AdvanceLifetime(object);
    if (Entered(object, sequence)) {
        --object.lifetime;
    }
}

__forceinline bool Outside(const Object& object, int bottom = -120) {
    return object.position.x > kStageWidth + 100 || object.position.x < -100 ||
           object.position.y > 1000 || object.position.y < bottom;
}

__forceinline void RefreshContact(Object& object) {
    if (object.collision && ++object.action_data[0] >= 6) {
        object.action_data[0] = 0;
        object.collision = AttackObject::kNoContact;
    }
}

__forceinline bool CanUpdateShot(Object& object) {
    if (object.collision == AttackObject::kClashCanceled) {
        --object.lifetime;
        return false;
    }
    if (object.sequence == 0 && object.SpawnOnHit(0, 0, 3)) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline bool Canceled(Object& object) {
    if (object.collision == AttackObject::kClashCanceled) {
        --object.lifetime;
        return true;
    }
    return false;
}

// Some flashes draw one last tick at alpha zero.
__forceinline bool DrainAlpha(Object& object, int amount) {
    if (object.channels.alpha < amount) {
        Retire(object);
        return false;
    }
    object.channels.alpha -= amount;
    return true;
}

// Other sprites disappear on the tick that would reduce alpha to zero.
__forceinline bool Fade(Object& object, unsigned char amount) {
    if (object.channels.alpha <= amount) {
        --object.lifetime;
        return false;
    }
    object.channels.alpha -= amount;
    return true;
}

__forceinline void GrowFlash(Object& object, unsigned char fade, float step) {
    if (object.channels.alpha >= fade) {
        object.channels.alpha -= fade;
        object.scale.x += step;
        object.scale.y += step;
    } else {
        object.channels.alpha = 0;
        --object.lifetime;
    }
}

} // namespace reimu_objects
