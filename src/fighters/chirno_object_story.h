#pragma once

#include "fighters/chirno_object_motion.h"

namespace chirno_objects {

__forceinline bool StoryIce(Object& object, float gravity, bool sound) {
    if (object.collision == AttackObject::kClashCanceled) {
        return false;
    }
    object.speed.y -= gravity;
    object.rotation.z = -Atan2(object.speed.y, object.speed.x);
    if (object.collision != AttackObject::kNoContact || object.fighter->IsHit() ||
        object.position.y <= object.GroundHeight()) {
        ScatterIce(object, 900, 2, sound);
        return false;
    }
    return true;
}

__forceinline bool FollowStory(Object& object, bool low) {
    if (low ? object.fighter->action == 712 && object.fighter->sequence <= 1 :
              object.fighter->action >= 710 && object.fighter->action <= 714 &&
              object.fighter->sequence == 1) {
        object.position.x = object.fighter->position.x +
            Cos(-object.parameters[0]) * object.parameters[1] * object.direction;
        object.position.y = object.fighter->position.y +
            Sin(-object.parameters[0]) * object.parameters[1] + (low ? 100 : 220);
        return true;
    }
    return false;
}

__forceinline bool StoryFlake(Object& object, bool low) {
    object.parameters[1] *= 0.95f;
    object.scale.y = object.scale.x *= 0.98f;
    object.rotation.z += object.action_values[0];
    if (!object.action_data[0]) {
        if (object.channels.alpha <= 240) {
            object.channels.alpha += 15;
        } else {
            object.channels.alpha = 255;
            object.action_data[0] = 1;
        }
        if (FollowStory(object, low)) {
            if (object.action_data[1] >= 20) {
                object.action_data[0] = 2;
            }
        } else {
            object.action_data[0] = 2;
        }
    }
    if (object.action_data[0] == 1) {
        ++object.action_data[1];
        if (FollowStory(object, low)) {
            if (object.action_data[1] >= 20) {
                object.action_data[0] = 2;
            }
        } else {
            object.action_data[0] = 2;
        }
    }
    if (object.action_data[0] == 2) {
        FollowStory(object, low);
        return FadeThrough(object, 5);
    }
    return true;
}

__forceinline void StorySplinters(Object& object, float* args) {
    for (int i = 0; i < 4; ++i) {
        args[0] = -static_cast<float>(RandomRange(180));
        args[1] = RandomRange(5) + 5.0f;
        args[2] = 16.0f + (RandomRange(10) > 5);
        object.Spawn(910, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void StoryFan(Object& object, float* args, int count, int spread, float speed) {
    for (int i = 0; i < count; ++i) {
        args[0] = object.parameters[0] - spread + RandomRange(spread * 2);
        args[1] = RandomRange(30) * 0.1f + speed;
        object.Spawn(910, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void StoryBurst(Object& object, float* args) {
    int fast, medium, slow;
    switch (g_Difficulty) {
    case 3:
        fast = 3;
        medium = 3;
        slow = 3;
        break;
    case 2:
        fast = 3;
        medium = 2;
        slow = 2;
        break;
    case 1:
        fast = 4;
        medium = 2;
        slow = 1;
        break;
    case 0:
        fast = 3;
        medium = 1;
        slow = 0;
        break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
    default:
        return;
#endif
    }
    StorySplinters(object, args);
    args[2] = 5;
    StoryFan(object, args, fast, 15, 10);
    StoryFan(object, args, medium, 20, 6.5f);
    StoryFan(object, args, slow, 25, 3);
    args[1] = 0.3f;
    args[2] = 15;
    object.Spawn(910, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void GuardPoint(Object& object, Chirno* player, float height) {
    object.position.x = player->position.x + object.direction * 57;
    object.position.y = player->position.y + height;
}

} // namespace chirno_objects
