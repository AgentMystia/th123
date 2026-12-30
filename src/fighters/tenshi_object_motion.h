#pragma once

#include "fighters/tenshi.h"
#include "fighters/object_motion.h"
#include "fighters/object_setup.h"
#include "battle/environment.h"
#include "core/math.h"

namespace tenshi_objects {

typedef TenshiObject Object;

__forceinline bool Fade(Object& o, unsigned char amount) {
    if (o.channels.alpha > amount) {
        o.channels.alpha -= amount;
        return true;
    }
    return false;
}

__forceinline bool FadeBlue(Object& o, unsigned char amount) {
    if (!Fade(o, amount)) {
        return false;
    }
    o.channels.red -= amount;
    o.channels.green -= amount;
    return true;
}

__forceinline void Fragments(Object& o, int count) {
    float args[3];
    for (int i = 0; i < count; ++i) {
        args[0] = -static_cast<float>(RandomRange(180));
        args[1] = RandomRange(7) + 5.0f;
        args[2] = RandomRange(2) + 7.0f;
        o.Spawn(800, o.position.x + 10 - RandomRange(20), o.position.y + 10 - RandomRange(20),
                o.direction, 1, args, 3);
    }
}

__forceinline void Accelerate(Object& o) {
    ObjectSetup::StartMotion(o);
    o.parameters[1] += 2;
    if (o.parameters[1] >= 17.5f) {
        o.parameters[1] = 17.5f;
    }
    o.rotation.z = o.parameters[0];
}

__forceinline bool FadeRed(Object& o, unsigned char amount) {
    if (o.channels.alpha >= amount) {
        o.channels.alpha -= amount;
        o.channels.green -= amount;
        o.channels.blue -= amount;
        return true;
    }
    return false;
}

__forceinline bool HoldingRing(const Object& o) {
    return o.fighter->action == 410 || o.fighter->action == 411 ||
           o.fighter->action == 414 || o.fighter->action == 415;
}

__forceinline void RingParticle(Object& o, float* args) {
    if (args[3] <= 90 || args[3] >= 270) {
        o.Spawn(801, o.position.x + o.direction * (Cos(-args[3]) * 20),
                o.position.y + Sin(-args[3]) * 45, o.direction, -1, args, 3);
    } else {
        o.Spawn(801, o.position.x + o.direction * (Cos(-args[3]) * 20),
                o.position.y + Sin(-args[3]) * 45, o.direction, 1, args, 3);
    }
}

__forceinline void ReleaseRing(Object& o) {
    float args[4];
    o.fighter->collision = Object::kHitContact;
    for (float i = 0; i < 10; i += 1) {
        args[3] = i * 36 + 18;
        args[0] = Sin(args[3]) * 10;
        args[1] = Cos(args[3]) * 2 + 20;
        args[2] = 0;
        RingParticle(o, args);
        args[2] = 2;
        RingParticle(o, args);
    }
    o.fighter->PlayCharacterSound(1);
}

__forceinline void FollowOffset(Object& o) {
    o.position.x = o.fighter->position.x + o.action_values[0];
    o.position.y = o.fighter->position.y + o.action_values[1];
}

__forceinline void GroundWave(Object& o, short action) {
    float args[3];
    args[0] = RandomRange(20) - 75.0f;
    args[1] = 20;
    args[2] = 1;
    o.Spawn(action, o.position.x + RandomRange(action == 810 ? 40 : 10), o.GroundHeight() - RandomRange(50) - 25,
            o.direction, 1, args, 3);
    o.fighter->PlayCharacterSound(10);
    args[2] = 6;
    if (action == 810) {
        o.Spawn(action, o.position.x, o.GroundHeight(), o.direction, 1, args, 3);
    } else {
        o.Spawn(action, o.position.x + o.direction * 100, o.GroundHeight(), o.direction, 1, args, 3);
    }

    args[1] = 20;
    args[2] = 5;
    for (float i = 0; i < 5; i += 1) {
        args[0] = static_cast<float>(RandomRange(360));
        if (args[0] >= 0 && args[0] <= 180) {
            o.Spawn(action, o.position.x, o.GroundHeight(), o.direction, 1, args, 3);
        } else {
            o.Spawn(action, o.position.x, o.GroundHeight(), o.direction, -1, args, 3);
        }
    }
    for (float i = 0; i < 5; i += 1) {
        args[0] = -static_cast<float>(RandomRange(90)) - 45;
        args[1] = RandomRange(10) + 8.0f;
        args[2] = RandomRange(3) + 2.0f;
        o.Spawn(action, o.position.x, o.GroundHeight(), o.direction, -1, args, 3);
    }
}

__forceinline void AtGround(Object& o) {
    o.mask->position.x = o.position.x;
    o.mask->position.y = o.GroundHeight();
}

} // namespace tenshi_objects
