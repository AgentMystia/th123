#pragma once

#include "fighters/tenshi_object_beam.h"

namespace tenshi_objects {

__forceinline void OrbitDash(Object& o) {
    if (!o.fighter->hit_stop) {
        o.action_values[0] += 15;
        if (o.action_values[0] >= 360) {
            o.action_values[0] = 0;
        }
    }
    if (o.action_values[0] >= 0 && o.action_values[0] <= 180) {
        o.layer = -1;
    } else {
        o.layer = 1;
    }
}

__forceinline void BurstFlare(Object& o) {
    float args[] = {0, 0, 1};
    o.Spawn(851, o.position.x, o.position.y, 1, 1, args, 3);
    args[2] = 2;
    o.Spawn(851, o.position.x, o.position.y, 1, 1, args, 3);
    args[2] = 3;
    o.Spawn(851, o.position.x, o.position.y, 1, 1, args, 3);
    args[2] = 4;
    o.Spawn(851, o.position.x, o.position.y, 1, 1, args, 3);
    for (int i = 0; i < 12; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(25) + 10.0f;
        args[2] = 5;
        o.Spawn(851, o.position.x, o.position.y, 1, 1, args, 3);
    }
}

__forceinline void QuakeImpact(Object& o, float stage) {
    if (o.opponent->position.y == o.opponent->GroundHeight()) {
        float args[] = {0, 0, stage};
        o.Spawn(853, o.opponent->position.x, 0, o.direction, 1, args, 3);
    }
}

__forceinline void QuakeWave(Object& o, bool final_wave) {
    float args[3];
    for (float i = 0; i < 22; i += 1) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = 20;
        args[2] = 5;
        o.Spawn(853, i * 60 + RandomRange(40), 20.0f - RandomRange(40),
                o.direction, 1, args, 3);
    }
    QuakeDebris(o, args, 14, 90, 60, 10, 5, 2, 853);
    QuakeDebris(o, args, 10, 120, 100, 8, 4, 3, 853);
    QuakeDebris(o, args, 8, 160, 120, 6, 3, 4, 853);
    o.fighter->PlayCharacterSound(final_wave ? 54 : 18);
    o.fighter->ShakeCamera(final_wave ? 20 : 10);
}

__forceinline void BeamTrail(Object& o, float rate, int cancel, int interval) {
    o.CheckGraze(0);
    o.scale.x += rate;
    o.CheckCancel(cancel);
    ObjectSetup::StartMotion(o);
    if (o.sequence_time % interval == 0) {
        float args[] = {o.parameters[0], 0, 2};
        o.Spawn(854, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    if (o.collision != Object::kNoContact) {
        o.action_values[0] = 0.1f;
        ++o.action_data[0];
        if (o.action_data[0] >= 5) {
            o.action_data[0] = 0;
            o.collision = Object::kNoContact;
        }
    } else {
        o.action_values[0] += 0.1f;
        if (o.action_values[0] >= 1) {
            o.action_values[0] = 1;
        }
    }
}

__forceinline void BeamSpark(Object& o, bool double_spark) {
    float args[3];
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = RandomRange(75) * 0.1f + 5;
    args[2] = 4;
    o.Spawn(854, o.position.x + 100 - RandomRange(200), o.position.y, o.direction, 1, args, 3);
    if (double_spark) {
        args[0] = static_cast<float>(RandomRange(90) + 135);
        args[1] = RandomRange(75) * 0.1f + 5;
        args[2] = 8;
        o.Spawn(854, o.position.x + 100 - RandomRange(200), o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline bool FadeSpark(Object& o, unsigned char amount) {
    if (o.channels.alpha >= amount) {
        o.channels.alpha -= amount;
        o.channels.blue -= amount;
        o.channels.green -= amount;
        return true;
    }
    return false;
}

__forceinline void Decelerate(Object& o, float rate, float limit) {
    ObjectSetup::StartMotion(o);
    o.parameters[1] *= rate;
    if (o.parameters[1] < limit) {
        o.parameters[1] = limit;
    }
}

__forceinline void RockShower(Object& o, float* args, int count, float sequence) {
    for (int i = 0; i < count; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(12) + 4.0f;
        args[2] = sequence;
        o.Spawn(855, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

__forceinline void RockShower(Object& o) {
    o.fighter->ShakeCamera(10);
    float args[3];
    RockShower(o, args, 6, 2);
    RockShower(o, args, 8, 3);
    RockShower(o, args, 10, 4);
}

__forceinline void BeamContact(Object& o) {
    if (o.sequence_time % 2 == 0) {
        float args[3];
        args[0] = o.parameters[0] + 30 - RandomRange(60);
        args[1] = RandomRange(40) + 30.0f;
        args[2] = 1;
        o.Spawn(857, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
    o.CheckGraze(0);
    o.CheckCancel(0);
    if (o.collision != Object::kNoContact) {
        ++o.action_data[1];
        if (o.action_data[1] >= 4) {
            o.action_data[1] = 0;
            o.collision = Object::kNoContact;
            o.collision_limit = 1;
        }
    }
}

__forceinline void HaloSpark(Object& o, int count, int speed) {
    for (int i = 0; i < count; ++i) {
        float args[] = {static_cast<float>(RandomRange(360)),
                        static_cast<float>(RandomRange(speed)), 1};
        o.Spawn(859, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

} // namespace tenshi_objects
