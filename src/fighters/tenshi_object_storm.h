#pragma once

#include "fighters/tenshi_object_motion.h"

namespace tenshi_objects {

__forceinline void StormBurst(Object& o, short action, int first, int count) {
    float args[3] = {0, 0, static_cast<float>(first)};
    o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);
    args[2] = static_cast<float>(first + 2);
    o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);
    args[2] = static_cast<float>(first + 1);
    for (int i = 0; i < count; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(10) + 5.0f;
        o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void BeginStorm(Object& o) {
    o.fighter->action_data[1] = 1;
    o.sequence_time = 0;
    o.action_data[0] = 0;
    o.action_values[0] = 0;
}

__forceinline void StormSource(Object& o) {
    o.FollowSource(58, 107);
    if (o.fighter->action_data[4] == 1 && o.sequence_time % 2 == 0) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(600) + 100.0f;
        args[2] = 1;
        o.SpawnChild(940, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    if (o.fighter->action_data[4] == 2 && o.fighter->action_data[1] == 0) {
        BeginStorm(o);
        float args[4];
        args[0] = 0;
        args[1] = 0;
        args[2] = 14;
        switch (g_Difficulty) {
        case 3: args[3] = 5; break;
        case 2: args[3] = 4; break;
        case 1: args[3] = 3; break;
        case 0: args[3] = 1; break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
        default: args[3] = 1; break;
#endif
        }
        o.SpawnChild(940, o.position.x, o.position.y, o.direction, 1, args, 4);
    }
    if (o.fighter->action_data[4] == 3 && o.fighter->action_data[1] == 0) {
        BeginStorm(o);
        float args[5];
        args[0] = 0;
        if (RandomRange(100) <= 50) {
            args[0] = 45;
        }
        args[1] = 4;
        if (RandomRange(100) <= 50) {
            args[1] = -4;
        }
        args[2] = 15;
        args[3] = 100;
        switch (g_Difficulty) {
        // VC8 counts each write before sharing the two identical branches.
        case 3: args[4] = 360; break;
        case 2: args[4] = 360; break;
        case 1: args[4] = 300; break;
        case 0: args[4] = 180; break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
        default: args[4] = 180; break;
#endif
        }
        o.SpawnChild(940, o.position.x, o.position.y, o.direction, 1, args, 5);
        o.fighter->PlayCharacterSound(13);
    }
    if (o.fighter->action_data[4] == 4) {
        switch (g_Difficulty) {
        case 3: o.TurnTowardOpponent(0, 1, 100); break;
        case 2: o.TurnTowardOpponent(0, 0.75f, 100); break;
        case 1: o.TurnTowardOpponent(0, 0.5f, 100); break;
        }
        if (o.fighter->action_data[1] == 0) {
            BeginStorm(o);
            o.action_values[1] = 0;
            o.action_data[2] = 360;
            o.parameters[0] = -Atan2(o.opponent->position.y + 100 - o.position.y,
                                     o.direction * (o.opponent->position.x - o.position.x));
        }
        float args[3];
        args[0] = o.parameters[0] + static_cast<float>(o.action_data[2] * 0.5f) - RandomRange(o.action_data[2]);
        args[1] = RandomRange(30) + 20.0f;
        args[2] = 8;
        o.Spawn(940, o.position.x, o.position.y, o.direction, 1, args, 3);
        o.action_data[2] = 10;
    }
    if (o.fighter->action_data[4] == 5) {
        o.TurnTowardOpponent(0, 0.2f, 100);
        if (o.fighter->action_data[1] == 0) {
            o.fighter->action_data[1] = 1;
            o.sequence_time = 0;
            float args[] = {o.parameters[0], 0, 13};
            o.SpawnChild(940, o.position.x, o.position.y, o.direction, 1, args, 3);
        }
    }
    if (o.fighter->action_data[4] == 6) {
        o.TurnTowardOpponent(0, 0.2f, 100);
        if (o.fighter->action_data[1] == 0) {
            o.fighter->action_data[1] = 1;
            o.sequence_time = 0;
            float args[4];
            args[0] = o.parameters[0];
            args[1] = 0;
            args[2] = 13;
            o.SpawnChild(940, o.position.x, o.position.y, o.direction, 1, args, 3);
            switch (g_Difficulty) {
            case 3:
                args[0] = 0;
                args[1] = 0;
                args[2] = 14;
                args[3] = 2;
                o.SpawnChild(940, o.position.x, o.position.y, o.direction, 1, args, 4);
                break;
            case 2:
                args[0] = 0;
                args[1] = 0;
                args[2] = 14;
                args[3] = 1;
                o.SpawnChild(940, o.position.x, o.position.y, o.direction, 1, args, 4);
                break;
            }
        }
    }
    o.rotation.z -= 23;
}

__forceinline bool StormOver(const Object& o) {
    return o.fighter->hp <= 0 || o.fighter->action_values[4] > 0;
}

__forceinline void StormCircle(Object& o) {
    o.fighter->PlayCharacterSound(1);
    float args[3];
    for (float i = 0; i < 16; i += 1) {
        o.action_values[1] = i * 22.5f - o.action_values[0] * 3;
        args[0] = o.action_values[1] + 45;
        args[1] = 6 - o.action_values[0];
        args[2] = 2;
        o.Spawn(940, o.position.x + o.direction * (Cos(-o.action_values[1]) * 100),
                o.position.y + Sin(-o.action_values[1]) * 100, o.direction, 1, args, 3);
    }
    o.action_values[0] += 1;
}

__forceinline void StormSpiral(Object& o) {
    int interval;
    switch (g_Difficulty) {
    case 3: interval = 4; break;
    case 2: interval = 6; break;
    case 1: interval = 10; break;
    case 0: interval = 20; break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
    default: interval = 20; break;
#endif
    }
    if (o.sequence_time % interval == 0) {
        float args[3];
        for (float i = 0; i < 4; i += 1) {
            args[0] = i * 90 - o.parameters[0];
            args[1] = o.parameters[3];
            args[2] = 7;
            o.SpawnChild(940, o.position.x + o.direction * (Cos(-args[0]) * o.parameters[3]),
                         o.position.y + Sin(-args[0]) * o.parameters[3], o.direction, 1, args, 3);
        }
        o.parameters[0] += o.parameters[1];
        o.parameters[3] += 6;
    }
}

} // namespace tenshi_objects
