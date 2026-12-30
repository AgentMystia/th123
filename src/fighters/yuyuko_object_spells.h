#pragma once

#include "fighters/yuyuko_object_motion.h"
#include "fighters/butterfly_object_spells.h"

namespace yuyuko_objects {

__forceinline void GrowColumn(Object& o) {
    if (o.action_data[0] <= 1) {
        o.scale.y = o.scale.x = (1 - o.action_values[0]) * o.action_values[1];
        o.action_values[0] *= 0.85f;
        o.action_values[1] += 0.01f;
        if (o.action_values[0] <= 0.005f) {
            o.action_values[0] = 0;
            o.action_data[0] = 1;
        }
    }
    if (o.action_data[0] == 2) {
        o.scale.y = o.scale.x *= 0.8f;
    }
}

__forceinline void SpawnColumn(Object& o) {
    float args[3];
    args[0] = -60.0f - RandomRange(60);
    args[1] = ObjectSetup::RandomStep(120, 0.1f) + 10;
    args[2] = 1;
    o.Spawn(854, o.position.x + (100.0f - RandomRange(200)) * o.action_values[1],
            o.position.y, o.direction, 1, args, 3);
    args[0] = static_cast<float>(o.sequence_time * 5 + RandomRange(6));
    args[1] = 25;
    args[2] = 3;
    if (args[0] >= 0 && args[0] <= 180) {
        o.Spawn(854, o.position.x, o.position.y, o.direction, 1, args, 3);
    } else {
        o.Spawn(854, o.position.x, o.position.y, o.direction, -1, args, 3);
    }
}

__forceinline void ScatterPetals(Object& o, int range, int speed, int width) {
    float args[3];
    args[0] = -60.0f - RandomRange(20);
    args[1] = static_cast<float>(RandomRange(range)) + speed;
    args[2] = 1;
    o.Spawn(859, o.position.x - width / 2 + RandomRange(width), o.position.y,
            o.direction, 1, args, 3);
}

__forceinline bool OrbitLight(Object& o) {
    if (o.action_data[0] == 0) {
        o.scale.x += 0.1f;
        if (o.scale.x > 1) {
            o.scale.x = 1;
        }
        o.scale.y = o.scale.x;
        if (!o.linked_parent) {
            return false;
        }
        o.position.x = o.linked_parent->position.x;
        o.position.y = o.linked_parent->position.y;
        o.layer = o.linked_parent->layer;
        if (o.linked_parent->action_data[0] == 2) {
            o.action_data[0] = 1;
        }
    } else {
        o.scale.y = o.scale.x *= 0.98f;
        if (!Fade(o, 10)) {
            return false;
        }
    }
    return true;
}

__forceinline void OrbitPose(Object& o) {
    o.position.x = Cos(-o.parameters[0] - o.fighter->action_values[0]) *
                   o.parameters[1] * o.direction + o.fighter->position.x;
    o.position.y = Sin(-o.parameters[0] - o.fighter->action_values[0]) *
                   o.parameters[1] * 0.15f + o.fighter->position.y;
    if (Sin(o.fighter->action_values[0] - o.parameters[0]) > 0) {
        o.layer = -1;
    } else {
        o.layer = 1;
    }
    o.rotation.z = Cos(-o.parameters[0] - o.fighter->action_values[0]) * o.parameters[3] - 90;
}

__forceinline bool OrbitBlade(Object& o) {
    if (o.action_data[0] <= 1) {
        if (o.fighter->action == 619) {
            if (o.fighter->sequence <= 2) {
                OrbitPose(o);
            } else {
                o.collision_limit = 0;
                o.action_data[0] = 2;
            }
        } else {
            o.collision_limit = 0;
            o.action_data[0] = 2;
        }
    }
    if (o.action_data[0] == 0 && o.fighter->action_data[3] != 0) {
        o.action_data[0] = 1;
        o.collision_limit = 1;
    }
    if (o.action_data[0] == 1) {
        o.scale.y += 0.05f;
        if (o.scale.y > o.fighter->state[Yuyuko::kOrbitLevel] * 0.25f + 2) {
            o.scale.y = o.fighter->state[Yuyuko::kOrbitLevel] * 0.25f + 2;
        }
        o.CheckGraze(0);
        o.CheckCancel(0);
        if (o.collision != Object::kNoContact) {
            ++o.action_data[1];
            if (o.action_data[1] >= 30 - o.fighter->state[Yuyuko::kOrbitLevel] * 4) {
                o.action_data[1] = 0;
                o.collision_limit = 1;
                o.collision = Object::kNoContact;
            }
        }
    }
    if (o.action_data[0] == 2) {
        o.scale.y *= 0.94f;
        if (!Fade(o, 8)) {
            return false;
        }
    }
    if (Sin(-o.parameters[0] - o.fighter->action_values[0]) > 0) {
        o.layer = -1;
    } else {
        o.layer = 1;
    }
    return true;
}

__forceinline void OrbitDust(Object& o) {
    for (int i = 0; i < 4; ++i) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(50) * 0.1f + 5;
        // Sister sequences 6 and 9 scatter sprite types 4 and 7.
        args[2] = o.sequence + 4.0f - 6;
        o.Spawn(800, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

} // namespace yuyuko_objects
