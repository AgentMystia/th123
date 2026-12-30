#pragma once

#include "fighters/tenshi_object_motion.h"

namespace tenshi_objects {

__forceinline void FloatDust(Object& o) {
    ObjectSetup::StartMotion(o);
    o.parameters[1] -= 0.5f;
    if (o.parameters[1] < 0.5f) {
        o.parameters[1] = 0.5f;
    }
    o.position.x += o.direction * o.speed.x;
    o.position.y += o.speed.y * 0.25f;
    o.rotation.z += o.action_values[1];
    o.scale.y = o.scale.x += 0.02f;
}

__forceinline void QuakeDebris(Object& o, float* args, float count, float spacing,
                               int spread, int magnitude, float minimum, float sequence,
                               short action = 811) {
    for (float i = 0; i < count; i += 1) {
        args[0] = -static_cast<float>(RandomRange(90)) - 45;
        args[1] = RandomRange(magnitude) + minimum;
        args[2] = sequence;
        o.Spawn(action, i * spacing + RandomRange(spread), 20.0f - RandomRange(40),
                o.direction, 1, args, 3);
    }
}

__forceinline void Quake(Object& o) {
    float args[3];
    if (o.opponent->position.y <= o.opponent->GroundHeight()) {
        args[0] = 0;
        args[1] = 0;
        args[2] = 6;
        o.Spawn(811, o.opponent->position.x, o.opponent->position.y, o.direction, 1, args, 3);
    }
    for (float i = 0; i < 22; i += 1) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = 20;
        args[2] = 5;
        o.Spawn(811, i * 60 + RandomRange(40), 20.0f - RandomRange(40),
                o.direction, 1, args, 3);
    }
    QuakeDebris(o, args, 14, 90, 60, 10, 5, 2);
    QuakeDebris(o, args, 10, 120, 100, 8, 4, 3);
    QuakeDebris(o, args, 8, 160, 120, 6, 3, 4);
    o.fighter->PlayCharacterSound(18);
    o.ShakeCamera(10);
}

__forceinline void RearmKeystone(Object& o) {
    if (o.collision != Object::kNoContact) {
        ++o.action_data[1];
        if (o.action_data[1] >= 3) {
            o.collision = Object::kNoContact;
            o.action_data[1] = 0;
        }
    }
}

__forceinline void SendBack(Object& o) {
    o.parameters[1] = 0;
    o.action_data[0] = 1;
    o.collision_limit = 3;
    if (o.fighter->skill_levels[8] >= 2) {
        o.collision_limit = 4;
    }
    if (o.fighter->skill_levels[8] >= 4) {
        o.collision_limit = 5;
    }
}

__forceinline bool CatchKeystone(const Object& o) {
    return (o.fighter->position.x - o.position.x) * (o.fighter->position.x - o.position.x) +
           (o.fighter->position.y + 100 - o.position.y) *
           (o.fighter->position.y + 100 - o.position.y) <= 2500;
}

__forceinline void StoneDust(Object& o) {
    float args[3];
    args[1] = 20;
    args[2] = 4;
    for (float i = 0; i < 8; i += 1) {
        args[0] = i * 45 + RandomRange(30);
        if (args[0] >= 0 && args[0] <= 180) {
            o.Spawn(815, o.position.x, o.GroundHeight(), o.direction, 1, args, 3);
        } else {
            o.Spawn(815, o.position.x, o.GroundHeight(), o.direction, -1, args, 3);
        }
    }
}

__forceinline void LandStone(Object& o, short sequence) {
    o.position.y = o.GroundHeight();
    o.speed.x = 0;
    o.speed.y = 0;
    if (o.fighter->skill_levels[1] >= 1) {
        o.SetSequence(sequence);
    } else {
        o.SetSequence(sequence + 2);
    }
    StoneDust(o);
    o.ShakeCamera(10);
    o.fighter->PlayCharacterSound(12);
}

__forceinline bool StoneExpired(const Object& o, int interval) {
    int duration = interval;
    if (o.fighter->skill_levels[1] >= 2) {
        duration = interval * 2;
    }
    if (o.fighter->skill_levels[1] >= 3) {
        duration = interval * 3;
    }
    if (o.fighter->skill_levels[1] >= 4) {
        duration = interval * 4;
    }
    return (o.fighter->action >= 520 && o.fighter->action <= 523 &&
            o.fighter->sequence == 0 && o.fighter->frame == 0) ||
           o.sequence_time >= duration || o.hp <= 0;
}

__forceinline bool SinkStone(Object& o) {
    AtGround(o);
    o.speed.y = -1;
    if (o.channels.alpha < 10) {
        return false;
    }
    o.channels.alpha -= 10;
    return true;
}

__forceinline void BreakOrbit(Object& o) {
    float args[3];
    for (int i = 0; i < 3; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(10) + 4.0f;
        args[2] = 3;
        o.Spawn(816, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    for (int i = 0; i < 4; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(10) + 4.0f;
        args[2] = 4;
        o.Spawn(816, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void OrbitFighter(Object& o) {
    if (o.channels.alpha <= 245) {
        o.channels.alpha += 10;
    } else {
        o.collision_limit = 1;
        o.channels.alpha = 255;
    }
    if (o.collision != Object::kNoContact) {
        o.collision = Object::kNoContact;
    }
    o.position.x = o.fighter->position.x + o.direction * (Cos(-o.parameters[0]) * o.parameters[1]);
    o.position.y = o.fighter->position.y +
                   (Sin(-o.parameters[0]) * o.parameters[1] * o.action_values[0] + 100 -
                    o.action_values[1]);
    if (static_cast<int>(o.parameters[0]) % 360 >= -180) {
        o.layer = -1;
    } else {
        o.layer = 1;
    }
    o.action_values[1] *= 0.95f;
    o.action_values[0] += 0.05f;
    if (o.action_values[0] > 1) {
        o.action_values[0] = 1;
    }
    if (o.action_values[1] <= 0.01f) {
        o.action_values[1] = 0;
    }
}

__forceinline void AimStone(Object& o) {
    o.direction = o.fighter->direction;
    o.fighter->unknown_91c = 0;
    o.collision_limit = 1;
    o.collision = Object::kNoContact;
    o.SetSequence(1);
    o.parameters[0] = -Atan2(o.opponent->position.y + 100 - o.position.y,
                             o.direction * (o.opponent->position.x - o.position.x));
    if (o.parameters[0] >= 45) {
        o.parameters[0] = 45;
    }
    if (o.parameters[0] <= -45) {
        o.parameters[0] = -45;
    }
    o.parameters[1] = 15;
    o.channels.alpha = 255;
    o.layer = 1;
    --o.fighter->unknown_920[0];
}

__forceinline void LaunchOrbit(Object& o) {
    o.direction = o.fighter->direction;
    o.collision_limit = 1;
    o.collision = Object::kNoContact;
    o.SetSequence(2);
    o.action_values[1] = 1;
    o.action_values[2] = o.fighter->position.x;
    o.action_values[3] = o.fighter->position.y + 100;
    o.channels.alpha = 255;
    o.layer = 1;
    --o.fighter->unknown_920[0];
}

__forceinline void OrbitForward(Object& o) {
    o.SetVelocity(0, 5);
    o.action_values[2] += o.direction * o.speed.x;
    o.action_values[3] += o.speed.y;
    o.action_values[1] *= 0.9f;
    o.action_values[0] = (1 - o.action_values[1]) * 0.75f + 0.25f;
    o.position.x = o.action_values[2] + o.direction * (Cos(-o.parameters[0]) * o.parameters[1]);
    o.position.y = o.action_values[3] + Sin(-o.parameters[0]) * o.parameters[1] * o.action_values[0];
}

} // namespace tenshi_objects
