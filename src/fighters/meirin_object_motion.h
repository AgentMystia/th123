#pragma once

#include "fighters/meirin.h"
#include "fighters/object_motion.h"
#include "fighters/object_setup.h"
#include "battle/environment.h"
#include "core/math.h"

namespace meirin_objects {

typedef MeirinObject Object;

__forceinline bool Beginning(const Object& o, short next) {
    return o.sequence_time == 0 && o.frame_time == 0 && o.frame == 0 && o.sequence == next;
}

__forceinline bool Fade(Object& o, unsigned char step) {
    if (o.channels.alpha < step) {
        return false;
    }
    o.channels.alpha -= step;
    return true;
}

__forceinline bool FadeBlue(Object& o, unsigned char step) {
    if (!Fade(o, step)) {
        return false;
    }
    o.channels.red -= step;
    o.channels.green -= step;
    return true;
}

__forceinline bool FadeGreen(Object& o, unsigned char step) {
    if (!Fade(o, step)) {
        return false;
    }
    o.channels.red -= step;
    o.channels.blue -= step;
    return true;
}

__forceinline void Expand(Object& o, float decay, float minimum) {
    o.scale.y = o.scale.x += o.action_values[0];
    o.action_values[0] *= decay;
    if (o.action_values[0] <= minimum) {
        o.action_values[0] = minimum;
    }
}

__forceinline void Decelerate(Object& o, float step, float limit) {
    o.parameters[1] -= step;
    if (o.parameters[1] < limit) {
        o.parameters[1] = limit;
    }
    ObjectSetup::StartMotion(o);
}

__forceinline void Recover(Object& o, int delay) {
    if (o.collision != Object::kNoContact) {
        ++o.action_data[0];
        if (o.action_data[0] >= delay) {
            o.action_data[0] = 0;
            o.collision = Object::kNoContact;
        }
    }
}

__forceinline void ArcTrail(Object& o, short action, float offset = 7) {
    float args[3];
    args[0] = o.rotation.z + RandomRange(60) + 150;
    args[1] = RandomRange(60) * 0.1f;
    args[2] = o.sequence + offset;
    o.Spawn(action, o.position.x + RandomRange(50) - 25, o.position.y + RandomRange(50) - 25,
            o.direction, 1, args, 3);
}

__forceinline void ArcBurst(Object& o, short action, float offset = 7) {
    float args[3];
    args[2] = o.sequence + offset;
    for (int i = 0; i < 6; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(70) * 0.1f + 3;
        o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void ArcSpark(Object& o) {
    o.rotation.z += o.action_values[0];
    o.scale.y = o.scale.x *= 0.99f;
    o.speed.y -= 0.05f;
}

__forceinline void SlowSwirl(Object& o) {
    o.speed.x -= 0.5f;
    if (o.speed.x < 1) {
        o.speed.x = 1;
    }
}

__forceinline void Swirl(Object& o, float* args, bool wide, float& x, float& y) {
    ++o.action_data[0];
    args[0] = o.parameters[0] - 180;
    args[1] = RandomRange(4) + 2.0f;
    args[2] = o.action_values[0] + 7;

    if (!wide) {
        x = o.position.x + o.direction * (Cos(180 - o.action_data[0] * 24) * 60 - 20 -
                                          Sin(180 - o.action_data[0] * 24) * 50);
        y = Sin(180 - o.action_data[0] * 24) * 95 + o.position.y + 95;
    } else {
        x = o.position.x + o.direction * (Cos(180 - o.action_data[0] * 24) * 95 - 30 -
                                          Sin(180 - o.action_data[0] * 24) * 70);
        y = o.position.y + Sin(180 - o.action_data[0] * 24) * 145 + 135;
    }
    o.Spawn(801, x + RandomRange(40) - 20, y + RandomRange(40) - 20, o.direction, 1, args, 3);
    o.action_values[0] += 1;
    if (o.action_values[0] > 6) {
        o.action_values[0] -= 7;
    }
}

__forceinline void EndTrail(Object& o) {
    o.NextSequence();
    o.ClearTrail();
    o.speed.x = 0;
    o.speed.y = 0;
}

__forceinline void AtFrame(Object& o) {
    o.position.x = o.fighter->position.x + o.fighter->direction * o.fighter->attack_frame->effect_x;
    o.position.y = o.fighter->position.y - o.fighter->attack_frame->effect_y;
}

} // namespace meirin_objects
