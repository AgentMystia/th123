#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/udonge.h"
#include "fighters/object_motion.h"
#include "fighters/object_setup.h"

namespace udonge_objects {

typedef UdongeObject Object;
using ObjectMotion::AdvanceLifetime;
using ObjectMotion::Move;

__forceinline bool Entered(const Object& object, short sequence) {
    return !object.sequence_time && !object.frame_time && !object.frame &&
           object.sequence == sequence;
}

__forceinline void FinishShot(Object& object) {
    AdvanceLifetime(object);
    if (Entered(object, 1)) {
        --object.lifetime;
    }
    if (Entered(object, 2)) {
        --object.lifetime;
    }
}

__forceinline bool Fade(Object& object, unsigned char amount) {
    if (object.channels.alpha < amount) {
        --object.lifetime;
        return false;
    }
    object.channels.alpha -= amount;
    return true;
}

__forceinline bool Outside(const Object& object, float border = 100) {
    return object.position.x > kStageWidth + border || object.position.x < -border ||
           object.position.y > 960 + border || object.position.y < -border;
}

__forceinline void Slow(Object& object, float amount, float floor) {
    object.parameters[1] -= amount;
    if (object.parameters[1] < floor) {
        object.parameters[1] = floor;
    }
    ObjectSetup::StartMotion(object);
}

__forceinline bool CloneBullet(Object& object) {
    if (object.SpawnOnHit(0, 0, 3)) {
        --object.lifetime;
        return false;
    }
    Slow(object, 0.5f, 3);
    if (Outside(object)) {
        --object.lifetime;
        return false;
    }
    if (object.sequence_time <= 120 && !object.collision) {
        Move(object);
        return true;
    }
    for (int i = 0; i < 5; ++i) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = static_cast<float>(RandomRange(15) + 10);
        args[2] = 2;
        object.Spawn(800, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    --object.lifetime;
    return false;
}

__forceinline void FollowBullet(Object& object) {
    object.direction = object.linked_parent->direction;
    object.position.x = object.linked_parent->position.x +
                        object.linked_parent->direction * object.linked_parent->speed.x;
    object.position.y = object.linked_parent->position.y + object.linked_parent->speed.y;
    object.rotation.z = object.linked_parent->rotation.z;
    object.channels.alpha = object.linked_parent->channels.alpha;
}

__forceinline void MissilePiece(Object& object, float* args) {
    object.Spawn(801, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void Detonate(Object& object, bool heavy) {
    object.fighter->PlayCharacterSound(heavy ? 2 : 4);
    float args[3];
    args[0] = object.parameters[0];
    args[1] = object.parameters[1];
    if (!heavy && object.collision) {
        args[1] *= 0.25f;
    }
    args[2] = heavy ? 12.0f : 1.0f;
    if (object.sequence == (heavy ? 9 : 8)) {
        args[2] = heavy ? 11.0f : 10.0f;
    }
    MissilePiece(object, args);
    args[2] = 5;
    MissilePiece(object, args);
    MissilePiece(object, args);
    args[2] = 6;
    MissilePiece(object, args);
    MissilePiece(object, args);
}

__forceinline bool Blast(Object& object, short id) {
    if (!object.frame) {
        if (object.scale.x < 1) {
            object.scale.x += 0.2f;
            object.scale.y += 0.2f;
            if (object.scale.x >= 1) {
                object.scale.y = object.scale.x = 1;
                object.collision_limit = id == 811 || id == 852 ? 1 : 4;
                object.action_data[1] = 1;
            }
        }
        if (object.action_data[1] == 1) {
            const float increment = object.sequence_time % 2 * 0.1f;
            object.scale.y = object.scale.x = increment + 1;
        }
        object.CheckGraze(0);
        if (id == 852) {
            object.CheckCancel(3);
            if (object.sequence_time >= 120) {
                object.NextFrame();
                return false;
            }
        }
        if (id != 852 && id != 811 && object.collision) {
            if ((id == 810 && object.collision == AttackObject::kClashLost) ||
                (id == 900 && (object.collision == AttackObject::kClashLost ||
                               object.collision == AttackObject::kClashWon))) {
                object.action_data[0] = 5;
            }
            if (id != 825 && id != 900 && object.collision == AttackObject::kClashLost) {
                object.collision_limit = 0;
            }
            if (object.collision_limit > 0 && ++object.action_data[0] > 5) {
                object.action_data[0] = 0;
                object.collision = AttackObject::kNoContact;
            }
        }
        if (id != 852 && !object.collision_limit && object.scale.x >= 1) {
            if (id == 811) {
                object.NextFrame();
                return false;
            }
            object.frame = 1;
            object.frame_time = 0;
        }
    }
    if (id != 801 && object.frame == 1) {
        object.scale.x -= 0.1f;
        object.scale.y -= 0.1f;
        if (object.scale.x <= 0) {
            --object.lifetime;
            return false;
        }
    }
    return true;
}

__forceinline void ScatterLine(Object& object) {
    for (int offset = 80; offset < 305; offset += 15) {
        object.CreateEffect(201, object.position.x + object.direction * offset + RandomRange(15),
                            object.position.y + RandomRange(60), object.direction, 1);
    }
}

__forceinline bool BlastRing(Object& object, bool reverse) {
    if (reverse) {
        object.rotation.z -= object.action_values[0];
        object.action_values[0] *= 0.95f;
    } else {
        object.rotation.z += object.action_values[0];
        object.action_values[0] *= 0.9f;
    }
    object.scale.y = object.scale.x += object.action_values[1];
    object.action_values[1] *= reverse ? 0.85f : 0.95f;
    return Fade(object, 5);
}

} // namespace udonge_objects
