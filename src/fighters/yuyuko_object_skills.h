#pragma once

#include "fighters/yuyuko_object_motion.h"
#include "fighters/butterfly_object_skills.h"

namespace yuyuko_objects {

__forceinline void SweepBeam(Object& o) {
    o.action_values[0] += 3;
    if (o.action_values[0] > 90) {
        o.action_values[0] = 90;
    }
    o.rotation.z = Sin(o.action_values[0]) * o.parameters[0];
    if (o.frame >= 1) {
        o.action_values[1] += 9;
        if (o.action_values[1] > 90) {
            o.action_values[1] = 90;
        }
        o.scale.y = Sin(o.action_values[1]) * 2;
        o.CheckGraze(0);
        if (o.collision != Object::kNoContact) {
            ++o.action_data[0];
            if (o.action_data[0] >= 10) {
                o.action_data[0] = 0;
                o.collision = Object::kNoContact;
            }
        }
    }
}

__forceinline void Orbit(Object& o, bool contracting) {
    ++o.action_data[4];
    if (contracting) {
        o.parameters[1] = Cos(o.sequence_time * 9) * 150 + 150;
    }
    o.position.x = Cos(o.parameters[0] + o.action_data[4] * o.action_data[3]) * o.parameters[1] * o.direction +
                   o.action_values[0];
    o.position.y = Sin(o.parameters[0] + o.action_data[4] * o.action_data[3]) * o.parameters[1] +
                   o.action_values[1];
}

__forceinline void SeekOrb(Object& o, float step, float limit) {
    if (o.direction * (o.position.x - o.action_values[3]) < 0) {
        o.speed.x += step;
        if (o.speed.x > limit) {
            o.speed.x = limit;
        }
    }
    if (o.direction * (o.position.x - o.action_values[3]) > 0) {
        o.speed.x -= step;
        if (o.speed.x < -limit) {
            o.speed.x = -limit;
        }
    }
    if (o.position.y - o.action_values[4] > 0) {
        o.speed.y -= step;
        if (o.speed.y < -limit) {
            o.speed.y = -limit;
        }
    }
    if (o.position.y - o.action_values[4] < 0) {
        o.speed.y += step;
        if (o.speed.y > limit) {
            o.speed.y = limit;
        }
    }
}

__forceinline bool RestartedLeap(const Object& o) {
    return (o.fighter->action == 530 || o.fighter->action == 531) && o.fighter->frame == 0;
}

__forceinline void LeapGraze(Object& o) {
    int limit = 0;
    if (o.fighter->skill_levels[9] >= 2) {
        limit = 2;
    }
    if (o.fighter->skill_levels[9] >= 3) {
        limit = 5;
    }
    if (o.fighter->skill_levels[9] >= 4) {
        limit = 10;
    }
    if (limit > 0) {
        o.CheckGraze(limit);
    }
}

__forceinline void BreakLeap(Object& o) {
    for (int i = 0; i < 5; ++i) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(40) * 0.1f + 2;
        args[2] = 2;
        o.Spawn(817, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void LeapArc(Object& o) {
    if (o.sequence_time % 6 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), 2, 3};
        o.Spawn(817, o.position.x + 20 - RandomRange(40), o.position.y + 20 - RandomRange(40),
                o.direction, 1, args, 3);
    }
    o.speed.y -= 0.75f;
    if (o.position.y <= o.GroundHeight() && o.speed.y < 0) {
        o.speed.y = o.speed.x = 0;
        o.action_data[0] = 2;
        o.collision_limit = 0;
    }
}

__forceinline void CaptureSpark(Object& o, int range, float offset) {
    float args[3];
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = RandomRange(range) * 0.1f + offset;
    args[2] = 1;
    o.Spawn(822, o.position.x, o.position.y, o.direction, 1, args, 3);
}

__forceinline void CaptureFlash(Object& o) {
    float args[] = {0, 0, 5};
    o.Spawn(822, o.position.x, o.position.y, o.direction, o.layer, args, 3);
}

__forceinline void CaptureOrbit(Object& o) {
    o.action_values[3] = Cos(g_BattleFrame + o.parameters[3]) * 100 + o.opponent->position.x;
    o.action_values[4] = o.opponent->position.y + 100 + Sin(g_BattleFrame + o.parameters[3]) * 100;
    SeekOrb(o, 0.1f, 4);
}

__forceinline void ReleaseCapture(Object& o) {
    if (--o.fighter->state[Yuyuko::kCaptureCount] < 0) {
        o.fighter->state[Yuyuko::kCaptureCount] = 0;
    }
}

} // namespace yuyuko_objects
