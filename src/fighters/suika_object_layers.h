#pragma once

#include "fighters/suika_object_skills.h"

namespace suika_objects {

__forceinline void LayerTrail(Object& o, short action, int interval, bool minor) {
    if (o.sequence_time % interval == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), 0, minor ? 7.0f : 2.0f};
        const int radius = minor ? 20 : 100;
        o.Spawn(action, o.position.x + radius - RandomRange(radius * 2),
                o.position.y + radius - RandomRange(radius * 2), o.direction, 1, args, 3);
    }
}

__forceinline void ScatterLayer(Object& o, short action, float* args) {
    args[0] = -static_cast<float>(RandomRange(180));
    args[1] = RandomRange(3) + 10.0f;
    args[2] = 3;
    o.Spawn(action, o.position.x + 100 - RandomRange(200), o.position.y, o.direction, 1, args, 3);
}

__forceinline void LayerShard(Object& o, short action, float* args, float angle, float speed) {
    args[0] = angle;
    args[1] = speed;
    o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);
}

__forceinline void LayerImpact(Object& o, short action, bool secondary) {
    o.fighter->PlayCharacterSound(24);
    float args[3];
    for (int i = 0; i < (action == 910 ? 4 : 7); ++i) {
        ScatterLayer(o, action, args);
    }
    for (int angle = 0; angle < (action == 910 ? 180 : 360); angle += 60) {
        args[0] = angle + 30.0f;
        args[1] = RandomRange(5) + 10.0f;
        args[2] = 4;
        if (args[0] >= 0 && args[0] <= 180) {
            o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);
        } else {
            o.Spawn(action, o.position.x, o.position.y, o.direction, -1, args, 3);
        }
    }
    ScatterLayer(o, action, args);
    args[0] = 0;
    args[1] = 0;
    args[2] = secondary ? 10.0f : 5.0f;
    o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);

    if (action == 857) {
        if (secondary) {
            args[0] = -70;
            args[1] = 10;
            args[2] = 6;
            o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);
            LayerShard(o, action, args, -80, 11);
            LayerShard(o, action, args, -100, 11);
            LayerShard(o, action, args, -110, 10);
        } else {
            args[2] = 9;
            LayerShard(o, action, args, -80, 22);
            LayerShard(o, action, args, -100, 22);
            LayerShard(o, action, args, -60, 22);
            LayerShard(o, action, args, -120, 22);
        }
        return;
    }

    if (action == 821) {
        args[0] = -50;
        args[1] = 12;
    }
    if (action == 821 ? o.fighter->skill_levels[9] >= 2
                      : (g_Difficulty == 1 || g_Difficulty == 2 || g_Difficulty == 3)) {
        if (action == 910) {
            args[0] = -50;
            args[1] = 12;
        }
        args[2] = 6;
        o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);
        LayerShard(o, action, args, -70, 13);
        LayerShard(o, action, args, -110, 13);
        LayerShard(o, action, args, -130, 12);
    }
    if (action == 821 && o.fighter->skill_levels[9] >= 3) {
        LayerShard(o, action, args, -150, 11);
        LayerShard(o, action, args, -30, 11);
    }
    if (action == 821 && o.fighter->skill_levels[9] >= 4) {
        LayerShard(o, action, args, -165, 11);
        LayerShard(o, action, args, -15, 11);
    }
}

__forceinline void SmallImpact(Object& o, short action, bool grounded) {
    float args[3];
    if (grounded) {
        o.fighter->PlayCharacterSound(24);
        args[0] = 0;
        args[1] = 0;
        args[2] = 8;
        o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    for (int i = 0; i < (action == 910 ? 3 : 4); ++i) {
        args[0] = -static_cast<float>(RandomRange(180));
        args[1] = RandomRange(3) + 5.0f;
        args[2] = 3;
        o.Spawn(action, o.position.x + 10 - RandomRange(20), o.position.y + 10 - RandomRange(20),
                o.direction, 1, args, 3);
    }
}

__forceinline void RisingLayer(Object& o, float gravity) {
    o.scale.y = o.scale.x += o.action_values[0];
    o.speed.y -= gravity;
    o.action_values[0] -= 0.3f;
    if (o.action_values[0] < 0.05f) {
        o.action_values[0] = 0.05f;
    }
}

__forceinline void SpinLayer(Object& o) {
    o.rotation.z += o.action_values[0];
    o.action_values[1] += 0.05f;
    o.action_values[0] *= 0.95f;
    o.scale.y = o.scale.x += 0.005f;
    SlowTo(o, 0.25f, 0);
    o.speed.y += o.action_values[1];
}

__forceinline void SpreadLayer(Object& o, const Vec2& size) {
    o.scale.x += o.action_values[0];
    o.action_values[0] -= 0.2f;
    if (o.action_values[0] <= 0.05f) {
        o.action_values[0] = 0.05f;
    }
    o.scale.y = size.y + o.action_values[1];
    o.action_values[1] -= 0.1f;
    if (o.action_values[1] <= -0.025f) {
        o.action_values[1] = -0.025f;
    }
}

__forceinline void LayerRain(Object& o) {
    float args[3];
    switch (g_Difficulty) {
    case 3:
        args[0] = RandomRange(10) - 95.0f;
        args[1] = RandomRange(50) * 0.1f + 25;
        args[2] = 0;
        o.Spawn(910, o.position.x, o.position.y, o.direction, 1, args, 3);
        break;
    case 2:
        args[0] = RandomRange(10) - 95.0f;
        args[1] = RandomRange(50) * 0.1f + 20;
        args[2] = 0;
        o.Spawn(910, o.position.x, o.position.y, o.direction, 1, args, 3);
        break;
    case 1:
        args[0] = RandomRange(6) - 93.0f;
        args[1] = RandomRange(50) * 0.1f + 15;
        args[2] = 0;
        o.Spawn(910, o.position.x, o.position.y, o.direction, 1, args, 3);
        break;
    case 0:
        args[0] = -90;
        args[1] = RandomRange(50) * 0.1f + 10;
        args[2] = 0;
        o.Spawn(910, o.position.x, o.position.y, o.direction, 1, args, 3);
        break;
    }
    o.fighter->PlayCharacterSound(23);
    o.ShakeCamera(3);
}

} // namespace suika_objects
