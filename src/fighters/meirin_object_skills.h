#pragma once

#include "fighters/meirin_object_motion.h"

namespace meirin_objects {

__forceinline void BreakTint(Object& o, short action) {
    float args[4];
    for (int i = 0; i < 10; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(10) + 5.0f;
        args[2] = 2;
        args[3] = static_cast<float>(RandomRange(360));
        o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 4);
    }
    for (int i = 0; i < 7; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(10) + 10.0f;
        args[2] = i + 7.0f;
        // The arc ignores the hue, but the draw still advances the generator.
        args[3] = static_cast<float>(RandomRange(360));
        o.Spawn(801, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void TintTrail(Object& o, short action) {
    float args[4];
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = RandomRange(50) * 0.1f;
    args[2] = 2;
    args[3] = static_cast<float>((o.sequence_time * 8) % 360);
    o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 4);
    if (o.sequence_time % 2 == 0) {
        float spark[3];
        spark[0] = static_cast<float>(RandomRange(360));
        spark[1] = RandomRange(10) + 5.0f;
        spark[2] = RandomRange(7) + 7.0f;
        o.Spawn(801, o.position.x, o.position.y, o.direction, 1, spark, 3);
    }
}

__forceinline void FollowFrame(Object& o) {
    o.position.x = o.fighter->position.x + o.direction * o.fighter->attack_frame->effect_x;
    o.position.y = o.fighter->position.y - o.fighter->attack_frame->effect_y;
}

__forceinline bool FadeRed(Object& o, unsigned char step) {
    if (!Fade(o, step)) {
        return false;
    }
    o.channels.blue -= step;
    o.channels.green -= step;
    return true;
}

__forceinline void Dim(Object& o) {
    if (o.channels.alpha >= 10) {
        o.channels.alpha -= 10;
        o.channels.green -= 10;
        o.channels.blue -= 10;
    }
}

__forceinline void Brighten(Object& o, unsigned char step) {
    if (o.channels.alpha <= 255 - step) {
        o.channels.alpha += step;
        o.channels.green += step;
        o.channels.blue += step;
    } else {
        o.channels.alpha = 255;
        o.channels.green = 255;
        o.channels.blue = 255;
    }
}

__forceinline void GrowRing(Object& o, float minimum) {
    o.scale.x += o.action_values[0];
    o.action_values[0] -= 0.1f;
    if (o.action_values[0] < minimum) {
        o.action_values[0] = minimum;
    }
    o.scale.y = o.scale.x;
}

__forceinline bool Rising(Object& o) {
    return o.fighter->action == 520 || o.fighter->action == 521;
}

__forceinline bool Falling(Object& o) {
    return o.fighter->action == 525 || o.fighter->action == 526;
}

__forceinline void FollowOverlay(Object& o) {
    o.position.x = o.fighter->position.x + o.direction * o.fighter->attack_frame->effect_x;
    o.position.y = o.fighter->position.y;
    if (o.fighter->action < 530 || o.fighter->action > 534 || o.fighter->sequence == 2) {
        o.action_data[0] = 1;
    }
}

// These two random offsets underflow as unsigned integers before their
// conversion to float. Preserve the source game's out-of-range particles.
__forceinline void SwirlSpark(Object& o) {
    float args[] = {static_cast<float>(RandomRange(360)), RandomRange(4) + 10.0f,
                    o.action_values[0] + 7};
    o.Spawn(801, o.position.x + o.direction * (120.0f + (RandomRange(40) - 20)),
            o.position.y + 130 + (RandomRange(40) - 20), o.direction, 1, args, 3);
    o.action_values[0] += 1;
    if (o.action_values[0] > 6) {
        o.action_values[0] -= 7;
    }
}

__forceinline bool ChargeActive(Object& o) {
    return (o.fighter->action == 565 || o.fighter->action == 566) &&
           (o.fighter->sequence != 2 || o.fighter->frame != 2);
}

__forceinline void ChaseHand(Object& o, bool secondary) {
    float x, y;
    if (secondary) {
        x = o.fighter->position.x + o.fighter->direction *
            static_cast<float>(o.fighter->attack_frame->secondary_effect_x);
        y = o.fighter->position.y - o.fighter->attack_frame->secondary_effect_y;
    } else {
        x = o.fighter->position.x + o.fighter->direction *
            static_cast<float>(o.fighter->attack_frame->effect_x);
        y = o.fighter->position.y - o.fighter->attack_frame->effect_y;
    }
    o.action_data[0] += 6;
    o.SetHue(o.action_data[0]);
    o.scale.x += 0.06f;
    if (o.scale.x > 1) {
        o.scale.x = 1;
    }
    o.scale.y = o.scale.x;
    float args[] = {static_cast<float>(o.action_data[0]), o.scale.x, 2};
    o.Spawn(826, o.position.x, o.position.y, o.direction, 1, args, 3);
    o.speed.x = (x - o.position.x) * 0.25f * o.direction;
    o.speed.y = (y - o.position.y) * 0.25f;
}

__forceinline bool FollowTint(Object& o, bool allow_windup) {
    if (allow_windup ? o.fighter->sequence > 2 : o.fighter->sequence != 2) {
        return false;
    }
    o.position.x = o.fighter->position.x;
    o.position.y = o.fighter->position.y;
    o.action_data[0] += 20;
    o.SetHue(o.action_data[0]);
    return true;
}

} // namespace meirin_objects
