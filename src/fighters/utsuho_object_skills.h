#pragma once

#include "fighters/utsuho_object_motion.h"

extern "C" __declspec(noinline) float __cdecl sqrtf(float);

namespace utsuho_objects {

__forceinline bool PillarSequence(const Utsuho& fighter) {
    return fighter.sequence == 1 || fighter.sequence == 2 ||
           fighter.sequence == 6 || fighter.sequence == 7;
}

__forceinline bool AimPillar(Object& object, bool angled) {
    if ((object.fighter->action != 520 && object.fighter->action != 521) ||
        !PillarSequence(*object.fighter)) {
        if ((object.fighter->action != 522 && object.fighter->action != 523) ||
            !PillarSequence(*object.fighter)) {
            return false;
        }
        object.position.x = object.fighter->position.x + object.direction * 137;
        object.position.y = object.fighter->position.y + (angled ? 146 : 149);
    } else {
        object.position.x = object.fighter->position.x + object.direction * 137;
        object.position.y = object.fighter->position.y + 136;
    }
    return true;
}

__forceinline bool CollapseColumn(Object& object) {
    object.collision_limit = 0;
    object.scale.y *= 0.85f;
    if (object.scale.y <= 0.01f) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline void PillarFlames(Object& object, float reach) {
    float args[] = {0, 0, 8};
    object.Spawn(815, object.position.x + reach * object.direction, 0,
                 object.direction, 1, args, 3);
    if (object.sequence_time % 3 == 0 && reach <= kStageWidth) {
        args[1] = 0.2f;
        args[2] = 7;
        if (object.fighter->skill_levels[1] >= 3) {
            args[2] = 9;
        }
        object.Spawn(815, object.position.x + reach * object.direction, 0,
                     object.direction, 1, args, 3);
    }
}

__forceinline bool IsRushBlast(const Object& object) {
    return object.fighter->action >= 530 && object.fighter->action <= 534;
}

__forceinline void SpawnRing(Object& object, float* args) {
    object.Spawn(820, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void EmitRing(Object& object, float* args, float size) {
    float i = 0;
    const double count = size;
    for (; i < count; ++i) {
        args[0] = static_cast<float>(i * (360.0 / size));
        SpawnRing(object, args);
    }
}

__forceinline void ReleaseRings(Object& object) {
    object.fighter->PlayCharacterSound(62);
    float args[3];
    args[0] = 0;
    args[1] = 0;
    float count = 12;
    if (object.fighter->skill_levels[2] >= 1) {
        count = 18;
    }
    if (object.fighter->skill_levels[2] >= 3) {
        count = 24;
    }
    if (!object.sequence) {
        args[1] = 1;
        args[2] = 3;
        SpawnRing(object, args);
        args[1] = 1;
        args[2] = 4;
        SpawnRing(object, args);
        args[1] = 1;
        args[2] = 7;
        EmitRing(object, args, count);
    }
    if (object.sequence == 1) {
        args[1] = 2;
        args[2] = 3;
        SpawnRing(object, args);
        args[1] = 2;
        args[2] = 4;
        SpawnRing(object, args);
        args[2] = 9;
        SpawnRing(object, args);
        args[1] = 2;
        args[2] = 7;
        EmitRing(object, args, count);
        args[1] = 3;
        EmitRing(object, args, count);
    }
    if (object.sequence == 2) {
        args[1] = 3;
        args[2] = 3;
        SpawnRing(object, args);
        args[1] = 3;
        args[2] = 4;
        SpawnRing(object, args);
        args[2] = 9;
        SpawnRing(object, args);
        SpawnRing(object, args);
        SpawnRing(object, args);
        args[1] = 4;
        args[2] = 7;
        EmitRing(object, args, count);
        args[1] = 5;
        EmitRing(object, args, count);
        args[1] = 6;
        EmitRing(object, args, count);
    }
    --object.lifetime;
}

__forceinline void RingParticle(Object& object, short id, float radius, float pose) {
    float args[3];
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = RandomRange(150) + radius;
    args[2] = pose;
    object.SpawnChild(id, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void ChargeWave(Object& object, short id, float size) {
    float args[] = {0, size, 4};
    object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void ReleaseCore(Object& object) {
    object.fighter->PlayCharacterSound(52);
    float args[3];
    args[0] = 0;
    args[1] = 0;
    if (!object.sequence) {
        args[0] = 45;
        args[1] = 60;
        if (object.fighter->action == 546) {
            args[0] = 30;
        }
        args[2] = 3;
        object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    --object.lifetime;
}

__forceinline void SatelliteSparks(Object& object, float* args) {
    for (int i = 0; i < 7; ++i) {
        args[0] = static_cast<float>(RandomRange(180)) - 90;
        args[1] = RandomRange(12) + 8.0f;
        args[2] = 5;
        object.Spawn(822, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void ReleaseSatellite(Object& object) {
    object.fighter->PlayCharacterSound(64);
    if (object.fighter->charging) {
        float args[] = {object.parameters[3], 0, 6};
        object.Spawn(822, object.position.x, object.position.y, object.direction, 1, args, 3);
        SatelliteSparks(object, args);
    } else {
        float args[] = {object.parameters[3], 17.5f, 2};
        if (object.fighter->skill_levels[11] >= 2) {
            args[2] = 3;
        }
        if (object.fighter->skill_levels[11] >= 3) {
            args[2] = 4;
        }
        object.Spawn(822, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[2] = 0;
        object.Spawn(822, object.position.x, object.position.y, object.direction, 1, args, 3);
        SatelliteSparks(object, args);
    }
    --object.lifetime;
}

__forceinline bool JetEmitter(Object& object) {
    const float offset_x = static_cast<float>(object.fighter->direction) *
                           object.fighter->attack_frame->effect_x;
    const float offset_y = static_cast<float>(object.fighter->attack_frame->effect_y);
    if (object.fighter->action < 560 || object.fighter->action > 563) {
        --object.lifetime;
        return false;
    }
    object.action_values[0] = object.fighter->action_values[4] - 90;
    if (object.sequence_time * 5 >= 5) {
        object.parameters[1] = 120;
        int shots = 0;
        if (object.fighter->skill_levels[3] >= 1) {
            shots = 1;
        }
        if (object.fighter->skill_levels[3] >= 3) {
            shots = 2;
        }
        if (object.fighter->skill_levels[3] >= 4) {
            shots = 3;
        }
        if (object.fighter->sequence == 1 ||
            (object.fighter->sequence == 2 && object.action_data[0] < shots)) {
            if (object.sequence_time % 7 == 0) {
                float args[] = {object.parameters[0] + object.action_values[0], 0, 1};
                object.Spawn(825, object.position.x, object.position.y,
                             object.direction, 1, args, 3);
                object.fighter->PlayCharacterSound(61);
                if (object.sequence == 2) {
                    ++object.action_data[4];
                }
                if (object.fighter->sequence == 2) {
                    ++object.action_data[0];
                }
            }
        } else {
            object.scale.y = object.scale.x *= 0.85f;
            if (!Fade(object, 15)) {
                return false;
            }
            object.channels.blue -= 15;
        }
    } else {
        object.parameters[1] = Sin(object.sequence_time * 5.0f) * 120;
    }
    object.position.x = object.fighter->position.x + object.direction *
        (Cos(-object.action_values[0] - object.parameters[0]) * object.parameters[1] + offset_x);
    object.position.y = object.fighter->position.y - offset_y +
        Sin(-object.action_values[0] - object.parameters[0]) * object.parameters[1];
    return true;
}

__forceinline void OrbitBurst(Object& object) {
    for (int i = 0; i < 7; ++i) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(8) + 4.0f;
        args[2] = 2;
        object.Spawn(826, object.position.x + object.direction * (Cos(-args[0]) * (args[1] * 2)),
                     object.position.y + Sin(-args[0]) * args[1], object.direction, 1, args, 3);
    }
    --object.lifetime;
}

__forceinline void TrackOrbit(Object& object) {
    const float dx = object.fighter->position.x - object.action_values[0];
    const float dy = object.fighter->position.y + 125 - object.action_values[1];
    float distance = sqrtf(dx * dx + dy * dy);
    if (distance > 60) {
        distance = 60;
    }
    const int facing = object.direction;
    const float angle = Atan2(dy, facing * dx);
    const double step = distance * 0.5;
    object.action_values[0] += object.direction * (Cos(angle) * step);
    object.action_values[1] += Sin(angle) * step;
    object.action_values[2] += 3;
    object.action_values[3] += 5;
    object.action_values[4] += 4.75f;
    if (object.action_values[3] >= 175) {
        object.action_values[3] = 175;
    }
    object.position.x = object.action_values[0] + object.direction *
        (Cos(object.parameters[1] + object.action_values[2]) * object.action_values[3]);
    object.position.y = object.action_values[1] +
        Sin(object.parameters[1] + object.action_values[2]) * object.action_values[3] * 0.25f;
    if (Sin(object.parameters[1] + object.action_values[2]) > 0) {
        object.layer = -1;
    } else {
        object.layer = 1;
    }
}

__forceinline void OrbShot(Object& object) {
    float args[3];
    const float angle = -Atan2(object.fighter->position.y + 140 - object.position.y,
                     object.direction * (object.fighter->position.x +
                     object.fighter->direction * 10 - object.position.x));
    args[0] = angle + 180;
    args[1] = 25;
    args[2] = 1;
    object.Spawn(827, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[1] = 0.25f;
    args[2] = 3;
    object.Spawn(827, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(66);
}

} // namespace utsuho_objects
