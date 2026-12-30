#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/object_motion.h"
#include "fighters/object_setup.h"
#include "fighters/sakuya.h"

namespace sakuya_objects {

typedef SakuyaObject Object;

using ObjectMotion::AdvanceLifetime;
using ObjectMotion::Move;

__forceinline void Move(Object& object, const float& lateral) {
    object.position.x += object.direction * lateral;
    object.position.y += object.speed.y;
}

using ObjectSetup::RandomStep;
using ObjectSetup::StartMotion;

__forceinline bool EnteredFrame(const Object& object, short frame) {
    return !object.frame_time && object.frame == frame;
}

__forceinline bool Entered(const Object& object, short sequence) {
    return !object.sequence_time && EnteredFrame(object, 0) && object.sequence == sequence;
}

__forceinline bool Outside(const Object& object) {
    return object.position.x > kStageWidth + 100 || object.position.x < -100 ||
           object.position.y > 1000 || object.position.y < -160;
}

__forceinline bool Dim(Object& object, int amount) {
    if (object.channels.alpha <= amount) {
        return false;
    }
    object.channels.alpha -= amount;
    return true;
}

__forceinline bool Fade(Object& object, int amount) {
    if (!Dim(object, amount)) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline void AttachToParent(Object& object) {
    object.position.x = object.linked_parent->position.x;
    object.position.y = object.linked_parent->position.y;
    object.direction = object.linked_parent->direction;
}

__forceinline bool FollowFrame(Object& object, short frame) {
    if (!object.linked_parent) {
        return false;
    }
    object.direction = object.linked_parent->direction;
    if (object.linked_parent->frame != frame) {
        return false;
    }
    AttachToParent(object);
    return true;
}

__forceinline bool Deflected(const Object& object) {
    return object.collision == AttackObject::kBlocked || object.collision == AttackObject::kClashLost ||
           object.collision == AttackObject::kGrazed || object.collision == AttackObject::kClashWon;
}

__forceinline void Rebound(Object& object, float step, float height) {
    object.speed.x = -object.speed.x * (0.5f - RandomRange(30) * 0.01f);
    object.speed.y = RandomStep(30, step) + height;
}

__forceinline bool Fall(Object& object) {
    object.rotation.z -= 30;
    object.speed.y -= 0.5f;
    return Dim(object, 10);
}

__forceinline void StartTrail(Object& object, int length) {
    if (EnteredFrame(object, 0)) {
        object.SetTrail(994, 4, length, 2, kBlendAdd);
    }
}

__forceinline void MoveAndFinish(Object& object, short frame) {
    Move(object);
    if (Outside(object)) {
        --object.lifetime;
        return;
    }
    AdvanceLifetime(object);
    if (EnteredFrame(object, frame)) {
        --object.lifetime;
    }
}

__forceinline void AddLayer(Object& object, short action, float sequence) {
    float args[] = {object.parameters[0], 0, sequence};
    object.SpawnChild(action, object.position.x, object.position.y, object.direction, -1, args, 3);
}

__forceinline bool Reflected(const Object& object) {
    return object.collision == AttackObject::kBlocked || object.collision == AttackObject::kClashLost ||
           object.collision == AttackObject::kArmoredHit || object.collision == AttackObject::kGrazed ||
           object.collision == AttackObject::kClashWon;
}

__forceinline void ReverseFlight(Object& object, bool from_wall) {
    object.ClearTrail();
    if (from_wall) {
        object.NextFrame();
    } else {
        object.SetFrame(1);
    }
    object.fighter->PlayCharacterSound(3);
    object.sequence_time = 0;
    object.speed.x = -object.speed.x;
    object.speed.y = RandomRange(40) * 0.1f + 6;
}

__forceinline bool FadeTrail(Object& object) {
    object.action_values[1] -= 20;
    // The last decrement wraps the sprite alpha before retiring the object.
    object.channels.alpha = static_cast<unsigned char>(static_cast<int>(object.action_values[1]));
    if (object.action_values[1] < 0) {
        return false;
    }
    object.SetTrailAlpha(static_cast<unsigned char>(object.action_values[1]));
    return true;
}

__forceinline void Bounce(Object& object, bool horizontal) {
    object.fighter->PlayCharacterSound(3);
    if (horizontal) {
        object.speed.x = -object.speed.x;
    } else {
        object.speed.y = -object.speed.y;
    }
    object.collision = AttackObject::kNoContact;
    object.NextSequence();
    object.rotation.z = -Atan2(object.speed.y, object.speed.x);
}

__forceinline bool BounceDown(Object& object, const Vec2& location) {
    if (object.frame == 1) {
        object.rotation.z += 30;
        object.speed.y -= 0.5f;
        if (location.y + object.speed.y <= 0 && object.speed.y < 0) {
            object.speed.y = -object.speed.y * 0.5f;
        }
        if (object.sequence_time >= 30 && !Dim(object, 20)) {
            return false;
        }
    }
    return true;
}

__forceinline bool BounceDown(Object& object) {
    return BounceDown(object, object.position);
}

__forceinline void NewTrail(Object& object, short action, float sequence) {
    float args[] = {object.parameters[0], 0, sequence};
    object.fighter->Spawn(action, object.position.x, object.position.y, object.direction, -1, args, 3);
}

__forceinline void FinishHit(Object& object, bool enlarge) {
    if (object.collision == AttackObject::kGrazed) {
        ++object.collision_limit;
        object.collision = AttackObject::kNoContact;
    }
    if (object.collision) {
        if (object.collision_limit > 0) {
            object.collision = AttackObject::kNoContact;
        } else {
            object.NextSequence();
            if (enlarge) {
                object.scale.x = 2;
                object.scale.y = 2;
            }
        }
    }
}

__forceinline bool OwnerHit(const Object& object) {
    return object.fighter->action > 49 && object.fighter->action < 150;
}

__forceinline bool OffStage(const Object& object) {
    return object.position.x > kStageWidth + 100 || object.position.x < -100 ||
           object.position.y > 960 || object.position.y < -120;
}

} // namespace sakuya_objects
