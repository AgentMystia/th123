#pragma once

#include "fighters/udonge_object_spells.h"

namespace udonge_objects {

__forceinline bool StoryMissile(Object& object) {
    if (object.fighter->hp <= 0) {
        --object.lifetime;
        return false;
    }
    if (!object.sequence_time) {
        float spark[] = {object.parameters[0], 0, 4};
        object.Spawn(900, object.position.x, object.position.y, object.direction, 1, spark, 3);
    }
    Exhaust(object, 900, 3);
    object.parameters[1] -= 1;
    if (object.parameters[1] <= 4) {
        object.parameters[1] = 4;
    }
    object.TurnTowardOpponent(0, 1, 100);
    object.rotation.z = object.parameters[0];
    ObjectSetup::StartMotion(object);
    Move(object);
    object.CheckGraze(0);
    object.CheckCancel(4);
    if (object.hp <= -600) {
        float args[] = {0, 0, 6};
        object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[2] = 7;
        object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 3);
        --object.lifetime;
        return false;
    }
    if (object.collision || object.sequence_time >= 300) {
        object.fighter->PlayCharacterSound(6);
        float args[] = {0, 0, 1};
        object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[2] = 2;
        for (int i = 0; i < 3; ++i) {
            args[0] = static_cast<float>(RandomRange(360));
            const float increment = RandomRange(50) * 0.1f;
            args[1] = increment + 15;
            object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
        args[2] = 6;
        object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[2] = 7;
        object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 3);
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline bool HiddenBullet(Object& object) {
    if (object.fighter->hp <= 0) {
        --object.lifetime;
        return false;
    }
    if (object.fighter->image_time > 0) {
        object.collision_limit = 1;
        if (object.channels.alpha < 245) {
            object.channels.alpha += 10;
        } else {
            object.channels.alpha = 255;
        }
    } else {
        object.collision_limit = 0;
        if (object.channels.alpha > 68) {
            object.channels.alpha -= 10;
        } else {
            object.channels.alpha = 64;
        }
    }
    Slow(object, 0.5f, 4);
    if (Outside(object)) {
        --object.lifetime;
        return false;
    }
    if (object.sequence_time > 420 || object.collision) {
        for (int i = 0; i < 3; ++i) {
            float args[] = {static_cast<float>(RandomRange(360)),
                            static_cast<float>(RandomRange(15) + 10), 2};
            object.Spawn(910, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
        --object.lifetime;
        return false;
    }
    Move(object);
    return true;
}

__forceinline void StopAtEdge(Object& object) {
    if (object.position.x > 1220 && object.direction * object.speed.x > 0) {
        object.speed.x = 0;
    }
    if (object.position.x < 60 && object.direction * object.speed.x < 0) {
        object.speed.x = 0;
    }
}

__forceinline void FaceOpponent(Object& object) {
    if (object.direction == 1 && object.position.x > object.opponent->position.x) {
        object.direction = -1;
        object.speed.x = -object.speed.x;
    }
    if (object.direction == -1 && object.position.x < object.opponent->position.x) {
        object.direction = 1;
        object.speed.x = -object.speed.x;
    }
}

} // namespace udonge_objects
