#pragma once

#include "fighters/tenshi_object_skills.h"
#include <cmath>

namespace tenshi_objects {

__forceinline bool FadeBeam(Object& o) {
    if (o.channels.green >= 15) {
        o.channels.green -= 15;
        o.channels.blue -= 15;
    } else {
        o.channels.green = 0;
        o.channels.blue = 0;
        if (o.channels.alpha < 20) {
            return false;
        }
        o.channels.alpha -= 20;
    }
    return true;
}

__forceinline bool HoldingBeam(const Object& o) {
    return o.fighter->action > 539 && o.fighter->action < 545;
}

__forceinline void BeamPair(Object& o) {
    float step = 18;
    if (o.fighter->skill_levels[2] >= 1) {
        step = 12;
    }
    if (o.fighter->skill_levels[2] >= 2) {
        step = 12;
    }
    float args[3];
    args[0] = -o.parameters[3] * Sin(o.action_values[2]);
    args[1] = 0;
    args[2] = 1;
    if (o.fighter->skill_levels[2] >= 4) {
        args[2] = 5;
    }
    if (o.action_values[2] <= 90) {
        o.SpawnChild(820, o.position.x + o.direction * (Cos(o.action_values[2]) * 20),
                     o.position.y + Sin(o.action_values[2]) * 60, o.direction, -1, args, 3);
    } else {
        o.SpawnChild(820, o.position.x + o.direction * (Cos(o.action_values[2]) * 20),
                     o.position.y + Sin(o.action_values[2]) * 60, o.direction, 1, args, 3);
    }

    args[0] = -o.parameters[3] * Sin(o.action_values[2] + 180);
    args[1] = 0;
    args[2] = 1;
    if (o.fighter->skill_levels[2] >= 4) {
        args[2] = 5;
    }
    if (o.action_values[2] <= -90 || o.action_values[2] >= 90) {
        o.SpawnChild(820, o.position.x + o.direction * (Cos(o.action_values[2] + 180) * 20),
                     o.position.y + Sin(o.action_values[2] + 180) * 60, o.direction, -1, args, 3);
    } else {
        o.SpawnChild(820, o.position.x + o.direction * (Cos(o.action_values[2] + 180) * 20),
                     o.position.y + Sin(o.action_values[2] + 180) * 60, o.direction, 1, args, 3);
    }
    o.action_values[2] += step;
    o.fighter->PlayCharacterSound(13);
}

__forceinline void SplitSparks(Object& o, float* args, int n) {
    for (int i = 0; i < n; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(10) + 4.0f;
        args[2] = static_cast<float>(n);
        o.Spawn(821, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void SplitRing(Object& o, float* args) {
    SplitSparks(o, args, 4);
    SplitSparks(o, args, 5);
    SplitSparks(o, args, 6);
}

__forceinline void SplitRing(Object& o) {
    float args[3];
    SplitRing(o, args);
}

__forceinline void CloseRing(Object& o) {
    float args[3];
    SplitRing(o, args);
    if (o.parameters[1] == 1) {
        o.fighter->ShakeCamera(10);
        o.fighter->PlayCharacterSound(15);
        for (int i = 0; i < 8; ++i) {
            args[0] = static_cast<float>(RandomRange(360));
            args[1] = RandomRange(10) + 4.0f;
            args[2] = 8;
            o.Spawn(821, o.position.x, o.fighter->position.y + 100, o.direction, 1, args, 3);
        }
        args[2] = 7;
        if (o.fighter->skill_levels[6] >= 3) {
            args[2] = 12;
        }
        o.Spawn(821, o.position.x, o.fighter->position.y + 100, o.direction, 1, args, 3);
    }
}

__forceinline void SpreadRing(Object& o) {
    o.position.x = o.fighter->position.x;
    ObjectMotion::Accumulate(o.action_values[0], o.action_values[1]);
    o.action_values[1] *= 0.85f;
    if (o.action_values[1] < 2) {
        o.action_values[1] = 2;
    }
    o.position.y = o.fighter->position.y + 100 + (o.action_values[0] + 100) * o.parameters[1];
}

__forceinline void WindRing(Object& o) {
    o.action_values[0] = o.fighter->position.x;
    o.action_values[1] = std::fabs(o.position.y - (o.fighter->position.y + 100));
    o.channels.alpha = 255;
    if (o.parameters[1] == 1) {
        if (o.sequence == 1) {
            o.SetSequence(2);
        } else {
            o.SetSequence(10);
        }
        o.action_values[2] = -90;
    } else {
        if (o.sequence == 1) {
            o.SetSequence(3);
        } else {
            o.SetSequence(11);
        }
        o.action_values[2] = 90;
    }
}

__forceinline void SpinRing(Object& o) {
    o.position.x = o.fighter->position.x + o.direction * (Cos(-o.action_values[2]) * o.action_values[1]);
    o.position.y = o.fighter->position.y + 100 + Sin(-o.action_values[2]) * o.action_values[1];
}

__forceinline bool Beginning(const Object& o, short sequence) {
    return o.sequence_time == 0 && o.frame_time == 0 && o.frame == 0 && o.sequence == sequence;
}

__forceinline void WindDust(Object& o) {
    if (RandomRange(100) <= 20) {
        float args[4];
        args[1] = RandomRange(3) + 6.0f;
        args[2] = 3;
        args[3] = 0;
        args[0] = static_cast<float>(RandomRange(360));
        if (args[0] >= 0 && args[0] <= 180) {
            o.Spawn(848, o.position.x, o.GroundHeight(), o.direction, 1, args, 3);
        } else {
            o.Spawn(848, o.position.x, o.GroundHeight(), o.direction, -1, args, 3);
        }
    }
}

__forceinline void EndWind(Object& o) {
    o.collision_limit = 0;
    o.action_data[0] = 1;
}

} // namespace tenshi_objects
