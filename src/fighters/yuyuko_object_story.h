#pragma once

#include "fighters/yuyuko_object_motion.h"

namespace yuyuko_objects {

__forceinline void StoryOrbit(Object& o) {
    o.position.x = Cos(-o.parameters[0]) * o.parameters[1] + o.action_values[0];
    o.position.y = Sin(-o.parameters[0]) * o.parameters[1] + o.action_values[1];
}

__forceinline void AimOrbit(Object& o) {
    o.action_values[3] = -Atan2(o.opponent->position.y + 100 - o.action_values[1],
                               o.direction * (o.opponent->position.x - o.action_values[0]));
}

__forceinline void FollowOrbit(Object& o) {
    o.action_values[4] += 0.5f;
    if (o.action_values[4] >= 5) {
        o.action_values[4] = 5;
    }
    o.SetVelocity(o.action_values[3], o.action_values[4]);
    o.action_values[0] += o.direction * o.speed.x;
    o.action_values[1] += o.speed.y;
    o.parameters[0] -= 4;
    StoryOrbit(o);
}

__forceinline void BreakStoryShot(Object& o) {
    if (o.position.x >= g_Camera.right || o.position.x <= g_Camera.left) {
        o.speed.x = -o.speed.x;
    }
    if (o.position.y >= g_Camera.top || o.position.y <= 0) {
        o.speed.y = -o.speed.y;
    }
    o.parameters[0] = -Atan2(o.speed.y, o.speed.x);
    o.fighter->PlayCharacterSound(11);
    float args[3];
    for (int i = 0; i < 45; i += 15) {
        args[0] = i + o.parameters[0] - 15;
        args[1] = RandomRange(50) * 0.1f;
        args[2] = 0;
        o.Spawn(902, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    // Both flashes retain the last fragment's heading and speed.
    args[2] = 5;
    o.Spawn(901, o.position.x, o.position.y, o.direction, 1, args, 3);
    args[2] = 4;
    o.Spawn(901, o.position.x, o.position.y, o.direction, 1, args, 3);
}

__forceinline void TightenOrbit(Object& o) {
    o.position.x = Cos(-o.parameters[0]) * o.parameters[1] * o.direction + o.action_values[0];
    o.position.y = Sin(-o.parameters[0]) * o.parameters[1] + o.action_values[1];
    o.parameters[1] -= 3;
    if (o.parameters[1] < 100) {
        o.parameters[1] = 100;
    }
    o.parameters[0] += 4;
}

__forceinline void OpenPortal(Object& o) {
    o.scale.x = (1 - o.action_values[1]) * 0.95f + 0.05f;
    o.scale.y = (1 - o.action_values[0]) * 0.95f + 0.05f;
    if (o.action_values[0] > 0) {
        o.action_values[0] *= 0.9f;
    }
    if (o.sequence_time >= 20) {
        o.action_values[0] = 0;
    }
    if (o.sequence_time >= 30 && o.action_values[1] > 0) {
        o.action_values[1] *= 0.9f;
    }
}

} // namespace yuyuko_objects
