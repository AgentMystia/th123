#pragma once

#include "fighters/yukari_object_motion.h"

#include <cmath>

namespace yukari_objects {

__forceinline void GrowVortex(Object& object) {
    object.scale.y = object.scale.x = Sin(object.sequence_time * 18);
    if (object.scale.x == 1) {
        object.action_data[0] = 1;
        object.collision_limit = 1;
    }
}

__forceinline void VortexLayer(Object& object, short action) {
    if (object.sequence_time % 5 == 0) {
        float args[] = {object.rotation.z, object.scale.x, 2};
        object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
        if (action == 853) {
            args[2] = 3;
            object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
    }
    if (action == 853 && object.sequence_time % 15 == 0) {
        float args[] = {0, 0, 4};
        object.Spawn(853, object.position.x, object.fighter->position.y, object.direction, -1, args, 3);
    }
}

__forceinline bool HoldVortex(Object& object, int frame) {
    if (object.fighter->frame <= frame) {
        object.FollowSource(150, 145);
        object.CheckGraze(0);
        if (object.collision && ++object.action_data[1] >= 5) {
            object.action_data[1] = 0;
            object.collision = AttackObject::kNoContact;
            object.collision_limit = 1;
        }
    } else {
        object.collision = AttackObject::kNoContact;
        object.collision_limit = 1;
        object.NextSequence();
        return false;
    }
    return true;
}

__forceinline bool ReleaseVortex(Object& object) {
    object.rotation.z -= 10;
    if (object.sequence_time == 2) {
        object.collision_limit = 0;
    }
    return object.sequence_time < 2 || Fade(object, 15);
}

__forceinline bool VortexSpark(Object& object, float speed) {
    if (speed > 0) {
        object.scale.y = object.scale.x += 0.025f;
        object.rotation.z -= 5;
    } else {
        object.scale.y = object.scale.x -= 0.025f;
        object.rotation.z += 5;
    }
    if (!FadeToBlue(object, 10)) {
        return false;
    }
    object.SetVelocity(-30, speed);
    Move(object);
    return true;
}

__forceinline void PullVortex(Object& object) {
    object.action_values[0] += 0.2f;
    if (object.action_values[0] > 8) {
        object.action_values[0] = 8;
    }
    object.fighter->recoil_x = object.action_values[0];
    if ((object.opponent->position.x > object.position.x && object.opponent->direction == 1) ||
        (object.opponent->position.x < object.position.x && object.opponent->direction == -1)) {
        object.fighter->recoil_x = -object.action_values[0];
    }
}

__forceinline bool VortexRing(Object& object) {
    if (!object.action_data[0]) {
        if (object.channels.alpha <= 240) {
            object.channels.alpha += 15;
        } else {
            object.channels.alpha = 255;
            object.action_data[0] = 1;
        }
        if (object.fighter->action != 603 || object.fighter->frame > 7) {
            object.action_data[0] = 2;
        }
    }
    if (object.action_data[0] == 1 && object.scale.x < 0.25f && !Fade(object, 10)) {
        return false;
    }
    if (object.action_data[0] == 2 && !Fade(object, 10)) {
        return false;
    }
    object.scale.y = object.scale.x *= 0.9f;
    return true;
}

__forceinline bool LaunchWheel(Object& object, short action) {
    object.scale.x = 1 - object.action_values[0];
    object.scale.y = 1 + object.action_values[0] * 2;
    object.action_values[0] *= 0.8f;
    if (object.action_values[0] <= 0.005f) {
        object.action_values[0] = 0;
        object.ignore_time_stop = 0;
    }
    if (object.fighter->action == action && object.fighter->frame == 6) {
        object.scale.y = object.scale.x = 1;
        object.NextSequence();
        if (action == 604) {
            object.speed.x = 8;
            object.speed.y = 20;
            object.gravity.y = 0.75f;
        }
        return false;
    }
    if (object.fighter->action != action) {
        object.scale.y = object.scale.x = 1;
        object.SetSequence(3);
        return false;
    }
    return true;
}

__forceinline void WheelLayer(Object& object) {
    float args[] = {0, 0, 4};
    object.SpawnChild(851, object.position.x, object.position.y, object.direction, -1, args, 3);
}

__forceinline bool CloseWheel(Object& object) {
    object.scale.x *= 0.8f;
    object.scale.y += 0.1f;
    if (object.scale.x <= 0.01f) {
        --object.lifetime;
        object.fighter->unknown_894 = false;
        return false;
    }
    return true;
}

__forceinline void TurnCorner(Object& object, float angle) {
    object.parameters[0] = angle;
    object.collision_limit = 1;
    object.collision = AttackObject::kNoContact;
    ++object.action_data[0];
}

__forceinline void TraceBoundary(Object& object) {
    // Each corner changes the angle tested by the next side of the rectangle.
    if (object.parameters[0] == 0) {
        object.position.y = 0;
        if (object.direction && object.position.x >= g_Camera.right) {
            object.position.x = g_Camera.right;
            TurnCorner(object, -90);
        }
        if (object.direction == -1 && object.position.x <= g_Camera.left) {
            object.position.x = g_Camera.left;
            TurnCorner(object, -90);
        }
    }
    if (object.parameters[0] == -90) {
        if (object.direction) {
            object.position.x = g_Camera.right;
        }
        if (object.direction == -1) {
            object.position.x = g_Camera.left;
        }
        if (object.position.y >= g_Camera.top) {
            object.position.y = g_Camera.top;
            TurnCorner(object, 180);
        }
    }
    if (object.parameters[0] == 180) {
        object.position.y = g_Camera.top;
        if (object.direction == -1 && object.position.x >= g_Camera.right) {
            object.position.x = g_Camera.right;
            TurnCorner(object, 90);
        }
        if (object.direction == 1 && object.position.x <= g_Camera.left) {
            object.position.x = g_Camera.left;
            TurnCorner(object, 90);
        }
    }
    if (object.parameters[0] == 90) {
        if (object.direction == -1) {
            object.position.x = g_Camera.right;
        }
        if (object.direction == 1) {
            object.position.x = g_Camera.left;
        }
        if (object.position.y <= 0) {
            object.position.y = 0;
            TurnCorner(object, 0);
        }
    }
}

__forceinline void BounceWheel(Object& object) {
    if ((object.direction * object.speed.x > 0 && object.position.x >= g_Camera.right) ||
        (object.direction * object.speed.x < 0 && object.position.x <= g_Camera.left)) {
        object.speed.x = -object.speed.x;
        object.fighter->PlayCharacterSound(57);
    }
    if (object.speed.y < 0 && object.position.y <= object.GroundHeight()) {
        object.speed.y *= -1;
        if (object.speed.y < 20) {
            object.speed.y = 20;
        }
        // The upper bound checks horizontal speed in the original.
        if (object.speed.x > 30) {
            object.speed.y = 30;
        }
        object.collision_limit = 1;
        object.collision = AttackObject::kNoContact;
        object.fighter->PlayCharacterSound(57);
    }
    object.rotation.z -= 30;
    object.speed.y -= object.gravity.y;
    Move(object);
}

__forceinline void EdgeSpark(Object& object, int range, float offset) {
    float args[] = {static_cast<float>(RandomRange(360)), RandomRange(range) * 0.1f + offset, 1};
    object.Spawn(855, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void SplitVertical(Object& object, float side) {
    float args[] = {90, 6, 3, side};
    object.Spawn(855, side > 0 ? g_Camera.right : g_Camera.left, object.position.y, 1, 1, args, 4);
    args[0] = -90;
    object.Spawn(855, side > 0 ? g_Camera.right : g_Camera.left, object.position.y, 1, 1, args, 4);
    --object.lifetime;
}

__forceinline void SplitHorizontal(Object& object, float side) {
    float args[] = {0, 6, 3, side};
    object.Spawn(855, object.position.x, side > 0 ? g_Camera.top : 0, 1, 1, args, 4);
    args[0] = 180;
    object.Spawn(855, object.position.x, side > 0 ? g_Camera.top : 0, 1, 1, args, 4);
    --object.lifetime;
}

__forceinline void EdgeMark(Object& object) {
    float args[3];
    // SplitHorizontal and SplitVertical supply one of the four edge codes.
#ifndef TH123_MATCH_RETAIL_LAYOUT
    args[0] = 0;
#endif
    if (object.parameters[3] == -2) {
        args[0] = 0;
    }
    if (object.parameters[3] == 2) {
        args[0] = 180;
    }
    if (object.parameters[3] == -1) {
        args[0] = 90;
    }
    if (object.parameters[3] == 1) {
        args[0] = -90;
    }
    args[1] = 0;
    args[2] = 4;
    object.Spawn(855, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void ReflectEdge(Object& object, float& speed) {
    speed = -speed;
    object.collision_limit = 1;
    object.collision = AttackObject::kNoContact;
}

__forceinline void HorizontalEdge(Object& object) {
    if (object.position.x >= g_Camera.right && object.speed.x > 0) {
        object.position.x = g_Camera.right;
        ReflectEdge(object, object.speed.x);
    }
    if (object.position.x <= g_Camera.left && object.speed.x < 0) {
        object.position.x = g_Camera.left;
        ReflectEdge(object, object.speed.x);
    }
}

__forceinline void VerticalEdge(Object& object) {
    if (object.position.y >= g_Camera.top && object.speed.y > 0) {
        object.position.y = g_Camera.top;
        ReflectEdge(object, object.speed.y);
    }
    if (object.position.y <= 0 && object.speed.y < 0) {
        object.position.y = 0;
        ReflectEdge(object, object.speed.y);
    }
}

__forceinline void TrackEdge(Object& object) {
    if (object.parameters[3] == -2) {
        object.position.y = 0;
        HorizontalEdge(object);
    }
    if (object.parameters[3] == 2) {
        object.position.y = g_Camera.top;
        HorizontalEdge(object);
    }
    if (object.parameters[3] == 1) {
        object.position.x = g_Camera.right;
        VerticalEdge(object);
    }
    if (object.parameters[3] == -1) {
        object.position.x = g_Camera.left;
        VerticalEdge(object);
    }
}

__forceinline void PinMark(Object& object) {
    if (object.parameters[0] == 0) {
        object.position.y = 0;
    }
    if (object.parameters[0] == 180) {
        object.position.y = g_Camera.top;
    }
    if (object.parameters[0] == -90) {
        object.position.x = g_Camera.right;
    }
    if (object.parameters[0] == 90) {
        object.position.x = g_Camera.left;
    }
}

__forceinline void DelayedGate(Object& object) {
    if (object.fighter->action == 606 || object.fighter->action == 656) {
        if (object.opponent->position.x - object.position.x > 0) {
            object.direction = 1;
        } else {
            object.direction = -1;
        }
        if (object.fighter->sequence == 2 && !object.action_data[0]) {
            ++object.action_data[1];
            if (object.action_data[1] >= object.parameters[1] * 2) {
                float args[] = {RandomRange(14) - 7.0f, RandomRange(15) + 60.0f, 1};
                object.Spawn(856, object.position.x, object.position.y, object.direction, 1, args, 3);
                args[2] = 2;
                object.Spawn(856, object.position.x, object.position.y, object.direction, 1, args, 3);
                object.fighter->PlayCharacterSound(2);
                object.action_data[0] = 1;
            }
        }
    } else {
        object.action_data[0] = 1;
    }
}

__forceinline void StretchGate(Object& object) {
    object.scale.y = object.action_values[0] * (1 - object.action_values[1]);
    object.action_values[1] *= 0.95f;
    if (object.sequence_time >= 15) {
        object.scale.x = object.action_values[0] * (1 - object.action_values[2]);
        object.action_values[2] *= 0.95f;
    }
}

__forceinline bool SpellBeam(Object& object) {
    object.rotation.z += 3;
    if (object.sequence_time >= 80) {
        object.scale.y = object.scale.x += 0.2f;
        return FadeToBlue(object, 25);
    }
    if (object.sequence_time % 6 == 0) {
        float args[] = {object.rotation.z, object.scale.x, 3};
        object.Spawn(857, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence_time == 40 || object.sequence_time == 45 || object.sequence_time == 50) {
        float args[] = {static_cast<float>(RandomRange(360)), 80.0f - object.sequence_time, 1};
        object.Spawn(857, object.position.x + Cos(180 - args[0]) * 1280 * object.direction,
                     object.position.y + Sin(180 - args[0]) * 1280, object.direction, 1, args, 3);
        object.fighter->PlayCharacterSound(22);
    }
    object.scale.y = object.scale.x = 1 - object.action_values[0];
    object.action_values[0] *= 0.9f;
    if (object.fighter->hp <= 0) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline void Train(Object& object) {
    float args[] = {0, 0, 1};
    object.Spawn(865, object.position.x, 0, object.direction, -1, args, 3);
}

} // namespace yukari_objects
