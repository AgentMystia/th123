#pragma once

#include "fighters/meirin_object_skills.h"

#include <cmath>

namespace meirin_objects {

__forceinline void FollowActor(Object& o, int x, float y) {
    o.position.x = o.fighter->position.x + o.direction * x;
    o.position.y = o.fighter->position.y + y;
}

__forceinline void GrowAura(Object& o) {
    o.position.x = o.fighter->position.x;
    o.position.y = o.fighter->position.y;
    o.scale.y = o.scale.x += 0.035f;
}

__forceinline bool DriftAura(Object& o) {
    ObjectSetup::StartMotion(o);
    o.parameters[1] -= 0.5f;
    if (o.parameters[1] < 0.5f) {
        o.parameters[1] = 0.5f;
    }
    o.rotation.z += o.action_values[1];
    o.action_values[1] *= 0.99f;
    o.scale.y = o.scale.x += 0.02f;
    if (o.sequence_time >= 0) {
        if (o.channels.alpha <= 5) {
            return false;
        }
        o.channels.alpha -= 5;
    }
    o.position.x += o.direction * o.speed.x;
    o.position.y += o.speed.y * 0.25f;
    return true;
}

__forceinline void BurstTrail(Object& o, short action) {
    float args[] = {0, 0.2f, 4};
    o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);
}

__forceinline void FlyBurst(Object& o, bool large) {
    if (o.sequence_time % 6 == 0) {
        BurstTrail(o, large ? 853 : 852);
    }
    o.scale.y = o.scale.x = Sin(o.sequence_time * 3.0f) * 0.2f + 1;
    if (large) {
        o.position.x += o.direction * 27.5f;
    } else {
        o.position.x += o.direction * 20;
    }
    o.CheckGraze(0);
    if (o.collision != Object::kNoContact) {
        ++o.action_data[1];
        if (o.action_data[1] >= (large ? 0 : 3)) {
            o.collision = Object::kNoContact;
            o.action_data[1] = 0;
        }
    }
    if (o.collision_limit <= 0) {
        o.action_data[0] = 1;
        o.scale.y = o.scale.x = 1.5f;
    }
}

__forceinline bool ShrinkBurst(Object& o) {
    o.scale.y = o.scale.x *= 0.9f;
    if (!Fade(o, 15)) {
        return false;
    }
    o.channels.green -= 15;
    o.channels.red -= 15;
    return true;
}

__forceinline void ExpandSprite(Object& o, float decay) {
    o.scale.y = o.scale.x += o.parameters[1];
    o.parameters[1] *= decay;
}

__forceinline void Orbit(Object& o) {
    o.parameters[0] += 1;
    o.parameters[1] += 1.5f;
    o.position.x = Cos(-o.parameters[0]) * o.parameters[1] * o.direction + o.action_values[0];
    o.position.y = Sin(-o.parameters[0]) * o.parameters[1] * 0.075f + o.action_values[1];
    if (Sin(-o.parameters[0]) >= 0) {
        o.layer = -1;
    } else {
        o.layer = 1;
    }
    o.SetHue(static_cast<int>(o.parameters[0]) + o.sequence_time);
}

__forceinline void FollowFan(Object& o) {
    o.position.x = o.fighter->position.x + o.direction * o.fighter->attack_frame->effect_x;
    o.position.y = o.fighter->position.y;
    if (o.fighter->action != 611) {
        o.action_data[0] = 1;
    } else if (o.fighter->sequence == 4) {
        o.action_data[0] = 1;
    }
}

} // namespace meirin_objects
