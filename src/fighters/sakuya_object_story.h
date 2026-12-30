#pragma once

#include "fighters/sakuya_object_spells.h"

namespace sakuya_objects {

__forceinline void StoryBounce(Object& object, bool horizontal) {
    if (horizontal) {
        object.speed.x = -object.speed.x;
    } else {
        object.speed.y = -object.speed.y;
    }
    if (object.sequence == 0) {
        object.speed.x *= 0.5f;
        object.speed.y *= 0.5f;
    }
    object.fighter->PlayCharacterSound(3);
    object.collision = AttackObject::kNoContact;
    object.NextSequence();
    object.rotation.z = -Atan2(object.speed.y, object.speed.x);
}

__forceinline void StoryEdges(Object& object) {
    if (object.direction * object.speed.x > 0 && object.position.x >= g_Camera.right) {
        StoryBounce(object, true);
    }
    if (object.direction * object.speed.x < 0 && object.position.x <= g_Camera.left) {
        StoryBounce(object, true);
    }
    if (object.speed.y > 0 && object.position.y >= g_Camera.top) {
        StoryBounce(object, false);
    }
    if (object.speed.y < 0 && object.position.y <= 0) {
        StoryBounce(object, false);
    }
}

__forceinline void HoldStoryHalo(Object& object) {
    if (++object.action_data[1] >= 600 || object.action_data[2] > 180) {
        object.action_data[0] = 2;
    }
    const float radius = object.scale.x * 90;
    if (sqrtf(Square(object.opponent->position.x - object.position.x) +
              Square(object.opponent->position.y + 100 - object.position.y)) < radius) {
        ++object.action_data[2];
        object.opponent->hit_stop = 2;
    }
}

__forceinline void CheckStoryGraze(Object& object) {
    switch (g_Difficulty) {
    case 3:
    case 2:
        object.CheckGraze(0);
        break;
    case 1:
        object.CheckGraze(10);
        break;
    case 0:
        object.CheckGraze(1);
        break;
    }
}

__forceinline void DeflectStory(Object& object) {
    if (object.fighter->hp <= 0 || Deflected(object)) {
        object.collision_limit = 0;
        object.fighter->PlayCharacterSound(3);
        object.SetFrame(2);
        object.ClearTrail();
        Rebound(object, 0.05f, 5);
    }
}

__forceinline void AimStory(Object& object) {
    object.collision_limit = 1;
    object.collision = AttackObject::kNoContact;
    object.NextSequence();
    object.TurnTowardOpponent(0, 360, 100);
    object.rotation.z = object.parameters[0] += RandomRange(30) - 15.0f;
    object.parameters[1] = RandomRange(30) * 0.1f + 3;
}

__forceinline bool StoryTrail(Object& object) {
    if (!object.linked_parent) {
        return false;
    }
    object.direction = object.linked_parent->direction;
    object.rotation.z = object.linked_parent->rotation.z;
    if (object.linked_parent->frame > 1) {
        return false;
    }
    object.position.x = object.linked_parent->position.x + object.direction * object.linked_parent->speed.x;
    object.position.y = object.linked_parent->position.y + object.linked_parent->speed.y;
    object.direction = object.linked_parent->direction;
    return true;
}

__forceinline bool StoryOutside(const Object& object) {
    return object.position.x > kStageWidth + 500 || object.position.x < -500 ||
           object.position.y > 1400 || object.position.y < -560;
}

__forceinline void FollowGuard(Object& object, int height) {
    object.position.x = object.fighter->position.x + object.direction * 57;
    object.position.y = object.fighter->position.y + height;
}

__forceinline void EntranceJump(Object& object) {
    object.speed.x = 15;
    object.speed.y = 15;
    object.gravity.y = 0.2f;
}

} // namespace sakuya_objects
