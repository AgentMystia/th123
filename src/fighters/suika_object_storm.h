#pragma once

#include "fighters/suika_object_fire.h"

namespace suika_objects {

__forceinline void StormTrail(Object& o, int radius) {
    if (o.sequence_time % 4 == 0) {
        float args[] = {0, 0, 5, 1};
        o.Spawn(940, o.position.x + RandomRange(radius * 2) - radius,
                o.position.y + RandomRange(radius * 2) - radius, o.direction, 1, args, 4);
    }
    o.CheckGraze(0);
    o.CheckCancel(0);
    if (o.collision != Object::kNoContact) {
        ++o.action_data[1];
        if (o.action_data[1] >= 10) {
            o.action_data[1] = 0;
            o.collision_limit = 1;
            o.collision = Object::kNoContact;
        }
    }
}

__forceinline void StormImpact(Object& o, float duration) {
    o.fighter->ShakeCamera(4);
    o.fighter->PlayCharacterSound(12);
    float args[] = {0, 0, 14, duration};
    if (duration == 90 && g_Difficulty == 1) {
        args[3] = 150;
    }
    o.Spawn(940, o.position.x, o.position.y, o.direction, 1, args, 4);
    args[2] = 15;
    args[3] = 1;
    o.Spawn(940, o.position.x, o.position.y, o.direction, 1, args, 4);
    args[2] = 16;
    args[3] = 1;
    o.Spawn(940, o.position.x, o.position.y, o.direction, 1, args, 4);
    args[2] = 4;
    for (float i = 0; i < 6; i += 1) {
        args[0] = i * 60 - 20 + RandomRange(40);
        args[1] = RandomRange(20) + 10.0f;
        o.Spawn(940, o.position.x, o.position.y, o.direction, 1, args, 4);
    }
}

__forceinline void AttachStorm(Object& o) {
    o.position.x = o.fighter->position.x - o.fighter->direction * 10;
    o.position.y = o.fighter->position.y + 250;
}

__forceinline void ChargeStorm(Object& o, int range, float offset) {
    o.scale.y = o.scale.x += 0.005f;
    AttachStorm(o);
    if (o.sequence_time % 2 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), RandomRange(range) + offset, 10};
        o.SpawnChild(940, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void StormRays(Object& o, int count, float step) {
    if (o.sequence_time % 4 == 0) {
        float args[3];
        for (float i = 0; i < count; i += 1) {
            args[0] = i * step + o.action_values[0];
            args[1] = 30;
            args[2] = 17;
            o.SpawnChild(940, o.position.x + o.direction * (Cos(180 - args[0]) * (args[1] * 60)),
                         o.position.y + Sin(180 - args[0]) * (args[1] * 60), o.direction, 1, args, 3);
        }
        o.action_values[0] += 3;
    }
}

__forceinline void StormSpark(Object& o) {
    if (o.sequence_time % 8 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), 15, 11};
        o.SpawnChild(940, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void ReleaseStorm(Object& o, float speed, float sequence) {
    float args[3];
    args[1] = speed;
    args[2] = sequence;
    args[0] = -Atan2(o.opponent->position.y + 100 - o.position.y,
                     o.direction * (o.opponent->position.x - o.position.x));
    o.Spawn(940, o.position.x, o.position.y, o.direction, 1, args, 3);
    o.fighter->PlayCharacterSound(17);
}

__forceinline void StormCore(Object& o) {
    if (o.speed.y > 0) {
        o.speed.y = 0;
    }
    o.scale.y = o.scale.x += o.action_values[0] + 0.005f;
    o.action_values[0] *= 0.85f;
    o.SetExtraBox(static_cast<int>(o.scale.x * -130), static_cast<int>(o.scale.y * 130),
                  static_cast<int>(o.scale.x * 130), static_cast<int>(o.scale.y * -130), 0, 0, 0);
    o.CheckGraze(0);
    o.CheckCancel(0);
    if (o.collision != Object::kNoContact) {
        ++o.action_data[1];
        if (o.action_data[1] >= 5) {
            o.action_data[1] = 0;
            o.collision = Object::kNoContact;
            o.collision_limit = 1;
        }
    }
    if (o.sequence_time >= o.parameters[3]) {
        o.action_data[0] = 1;
    }
}

} // namespace suika_objects
