#pragma once

#include "fighters/alice_object_motion.h"

namespace alice_objects {

__forceinline void ClearOffset(Object& object) {
    object.action_values[0] = 0;
    object.action_values[1] = 0;
}

__forceinline void EndCircle(Object& object) {
    object.SetSequence(3);
    ClearOffset(object);
}

__forceinline void CircleSpark(Object& object) {
    float args[3] = {0, 0, 9};
    object.Spawn(849, object.position.x + object.direction * (Cos(object.parameters[0]) * 5 + 135),
                 object.position.y + Sin(object.parameters[0]) * 15 + 3, object.direction, 1, args, 3);
}

__forceinline void MoveFromOwner(Object& object, const float& dx, int x, int y) {
    const float speed = dx;
    object.action_values[0] += speed * object.direction;
    object.action_values[1] += object.speed.y;
    object.position.x = object.fighter->position.x + object.direction * x + object.action_values[0];
    object.position.y = object.fighter->position.y + y + object.action_values[1];
}

__forceinline void Thrust(Object& object, const float& dx, int sequence) {
    object.speed.x -= 3;
    if (object.speed.x <= 1) {
        object.speed.x = 1;
    }
    object.speed.y -= 0.5f;
    if (object.speed.y < 0.5f) {
        object.speed.y = 0.5f;
    }
    MoveFromOwner(object, dx, 30, 100);
    object.fighter->collision = object.collision;
    if (object.sequence == sequence && object.sequence_time % 2 == 0 && object.frame >= 1) {
        float args[3];
        args[0] = object.action_values[2] = RandomRange(90) - 45.0f;
        args[1] = 0;
        args[2] = 5;
        object.Spawn(849, object.position.x + Cos(-object.action_values[2]) * 100 * object.direction,
                     object.position.y + Sin(-object.action_values[2]) * 100,
                     object.direction, 1, args, 3);
    }
}

__forceinline bool CircleTrail(Object& object) {
    object.scale.x += 0.05f;
    object.scale.y *= 0.85f;
    return Fade(object, 15);
}

__forceinline void StartCircleMotion(Object& object) {
    object.collision_limit = 1;
    object.collision = AttackObject::kNoContact;
    object.speed.x = 30;
    object.speed.y = 0;
}

__forceinline void CircleMotion(Object& object, const float& dx, int x, int y) {
    object.speed.x -= 3;
    if (object.speed.x <= 0.5f) {
        object.speed.x = 0.5f;
    }
    MoveFromOwner(object, dx, x, y);
}

__forceinline void CircleOffset(Object& object, int x, int y) {
    object.position.x = object.fighter->position.x + object.direction * (object.action_values[0] + x);
    object.position.y = object.fighter->position.y + y + object.action_values[1];
    StartMotion(object);
}

__forceinline void CircleWindup(Object& object) {
    if (!object.sequence_time && !object.frame_time && !object.frame) {
        object.collision_limit = 0;
        object.collision = AttackObject::kNoContact;
    }
    CircleOffset(object, 25, 95);
    object.action_values[0] += object.speed.x;
    object.action_values[1] += object.speed.y;
}

__forceinline void DiagonalThrust(Object& object, float angle, int x, int y) {
    if (!object.sequence_time && !object.frame_time && !object.frame) {
        float args[3] = {angle, 2, 13};
        object.Spawn(849, object.position.x, object.position.y, object.direction, 1, args, 3);
        object.parameters[0] = angle;
        object.parameters[1] = 30;
    }
    CircleOffset(object, x, y);
    object.parameters[1] -= 3;
    if (object.parameters[1] < 0.5f) {
        object.parameters[1] = 0.5f;
    }
    if (object.sequence_time >= 8) {
        object.collision_limit = 0;
    }
    object.action_values[0] += object.speed.x;
    object.action_values[1] += object.speed.y;
}

__forceinline void StartRing(Object& object) {
    if (object.sequence_time == 0) {
        float args[3] = {0, 0, 22};
        object.SpawnChild(849, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void OrbitDoll(Object& object, bool reverse) {
    object.position.x = object.fighter->position.x + object.direction *
        (Cos((reverse ? object.sequence_time + 18 : 18 - object.sequence_time) * 10) * 150 + 150);
    object.position.y = object.fighter->position.y + 50 +
        Sin((reverse ? object.sequence_time + 18 : 18 - object.sequence_time) * 10) * 50;
    object.scale.y = object.scale.x =
        Sin((reverse ? -18 - object.sequence_time : object.sequence_time - 18) * 10) * 0.15f + 1;
    if (object.sequence_time * 10 >= 180) {
        object.layer = reverse ? -1 : 1;
    }
}

__forceinline bool RingContact(Object& object) {
    if (object.sequence_time * 10 == 170) {
        object.collision_limit = 1;
        object.collision = AttackObject::kNoContact;
    }
    if (object.sequence_time * 10 == 190) {
        object.collision_limit = 0;
    }
    if (object.collision != AttackObject::kNoContact) {
        object.fighter->collision = object.collision;
    }
    return object.sequence_time * 10 < 350;
}

__forceinline bool DollRing(Object& object) {
    if (object.linked_parent) {
        object.layer = object.linked_parent->layer;
        if (object.linked_parent->sequence != 21 && object.linked_parent->sequence != 23) {
            return false;
        }
        FollowParent(object);
        object.scale.y = object.scale.x = object.linked_parent->scale.x * 2;
        if (object.channels.alpha <= 225) {
            object.channels.alpha += 30;
        } else {
            object.channels.alpha = 255;
        }
    } else {
        if (object.channels.alpha < 30) {
            return false;
        }
        object.scale.x += 0.1f;
        object.channels.alpha -= 30;
        object.channels.red -= 30;
        object.channels.green -= 30;
    }
    object.rotation.z += 25;
    return true;
}

__forceinline void CircleAttack(Object& object) {
    object.fighter->PlayCommonSound(27);
    object.collision_limit = 1;
    object.collision = AttackObject::kNoContact;
}

} // namespace alice_objects
