#pragma once

#include "fighters/suika_object_skills.h"

namespace suika_objects {

__forceinline void PullShot(Object& o, int interval) {
    if (o.sequence_time % interval == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), RandomRange(15) + 20.0f, 2};
        o.Spawn(900, o.position.x + o.direction * (Cos(180 - args[0]) * (args[1] * 60)),
                o.position.y + Sin(180 - args[0]) * (args[1] * 60), o.direction, 1, args, 3);
    }
}

__forceinline void PushShot(Object& o) {
    float args[] = {static_cast<float>(RandomRange(360)), RandomRange(25) + 15.0f, 2};
    o.Spawn(901, o.position.x, o.position.y, o.direction, 1, args, 3);
}

__forceinline void StoryVortex(Object& o, short action, float rate, float limit) {
    o.position.x = o.fighter->position.x;
    o.position.y = o.fighter->position.y + 100;
    if (o.scale.x < 1) {
        o.scale.y = o.scale.x += 0.1f;
        if (o.scale.x >= 1) {
            o.scale.x = 1;
            o.scale.y = 1;
            o.collision_limit = 1;
        }
    } else if (action == 900) {
        switch (g_Difficulty) {
        case 3: PullShot(o, 2); break;
        case 2: PullShot(o, 4); break;
        case 1: PullShot(o, 10); break;
        case 0: PullShot(o, 20); break;
        }
    } else {
        switch (g_Difficulty) {
        case 3: PushShot(o); break;
        case 2:
            if (o.sequence_time % 3 == 0) {
                PushShot(o);
            }
            break;
        case 1:
            if (o.sequence_time % 7 == 0) {
                PushShot(o);
            }
            break;
        case 0:
            if (o.sequence_time % 12 == 0) {
                PushShot(o);
            }
            break;
        }
    }
    o.CheckGraze(0);
    if (o.collision != Object::kNoContact) {
        ++o.action_data[1];
        if (o.action_data[1] >= 15) {
            o.action_data[1] = 0;
            o.collision_limit = 1;
            o.collision = Object::kNoContact;
        }
    }
    if (o.sequence_time % 10 == 0) {
        float args[] = {0, 0, 1};
        o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    o.action_values[0] += rate;
    if (o.action_values[0] > limit) {
        o.action_values[0] = limit;
    }
    if (o.position.x > o.opponent->position.x) {
        if (action == 900) {
            o.fighter->recoil_x += o.opponent->direction * o.action_values[0];
        } else {
            o.fighter->recoil_x -= o.opponent->direction * o.action_values[0];
        }
    } else {
        if (action == 900) {
            o.fighter->recoil_x -= o.opponent->direction * o.action_values[0];
        } else {
            o.fighter->recoil_x += o.opponent->direction * o.action_values[0];
        }
    }
}

__forceinline void StopVortexShot(Object& o) {
    o.NextSequence();
    o.speed.x = 0;
    o.speed.y = 0;
}

__forceinline void StoryFlame(Object& o) {
    float args[] = {0, 0, 1, 0};
    o.Spawn(921, o.position.x, o.position.y, o.direction, 1, args, 4);
    args[2] = 2;
    o.Spawn(921, o.position.x, o.position.y, o.direction, 1, args, 4);
}

__forceinline void RisingMist(Object& o, float limit) {
    o.rotation.z += o.action_values[0];
    o.action_values[1] += 0.1f;
    o.action_values[0] *= 0.95f;
    o.scale.y = o.scale.x += 0.005f;
    o.parameters[1] *= 0.95f;
    if (o.parameters[1] < limit) {
        o.parameters[1] = limit;
    }
    ObjectSetup::StartMotion(o);
    o.speed.y += o.action_values[1];
}

__forceinline void EmitMist(Object& o) {
    float args[] = {static_cast<float>(RandomRange(360)), RandomRange(7) + 3.0f, 2};
    o.Spawn(930, o.position.x + Cos(-args[0]) * (args[1] * 5),
            o.position.y + Sin(-args[0]) * (args[1] * 5), o.direction, 1, args, 3);
}

__forceinline void MistTimeout(Object& o, short duration) {
    if (o.action_data[1] >= duration) {
        o.action_data[0] = 2;
        o.scale.x *= 2;
        o.scale.y *= 2;
        o.collision_limit = 0;
    }
}

__forceinline void MistCore(Object& o) {
    if (o.action_data[0] <= 1 && o.fighter->hp <= 0) {
        o.scale.x *= 2;
        o.scale.y *= 2;
        o.action_data[0] = 2;
        o.channels.alpha = 255;
        o.collision_limit = 0;
    }
    if (o.action_data[0] == 0) {
        o.scale.y = o.scale.x -= 0.02f;
        if (o.channels.alpha >= 252) {
            o.channels.alpha = 255;
            o.action_data[0] = 1;
            o.collision_limit = 1;
        } else {
            o.channels.alpha += 3;
        }
    }
    if (o.action_data[0] == 1) {
        o.parameters[1] = 0.1f;
        o.TurnTowardOpponent(0, 360, 100);
        ObjectSetup::StartMotion(o);
        if (o.collision != Object::kNoContact) {
            o.scale.x *= 2;
            o.scale.y *= 2;
            o.action_data[0] = 2;
            o.collision_limit = 0;
        }
        ++o.action_data[1];
        switch (g_Difficulty) {
        case 3: MistTimeout(o, 300); break;
        case 2: MistTimeout(o, 240); break;
        case 1: MistTimeout(o, 180); break;
        case 0: MistTimeout(o, 120); break;
        }
    }
}

} // namespace suika_objects
