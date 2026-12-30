#pragma once

#include "fighters/chirno_object_motion.h"

namespace chirno_objects {

__forceinline bool HandFlake(Object& object, int step) {
    object.rotation.z += object.action_values[0];
    StartMotion(object);
    object.parameters[1] *= 0.9f;
    object.action_values[1] -= 0.1f;
    object.speed.y += object.action_values[1];
    object.scale.y = object.scale.x *= 0.97f;
    return Fade(object, step);
}

__forceinline bool HandGlow(Object& object, Chirno* player, int last, int fade) {
    if (player->frame <= last) {
        object.direction = player->direction;
        Hand(object, object.fighter);
        if (object.sequence_time % 2 == 0) {
            float args[3] = {static_cast<float>(RandomRange(360)), RandomRange(3) + 2.0f, 5};
            object.Spawn(848, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
    }
    if (object.fighter->frame >= fade) {
        object.scale.y = object.scale.x *= 0.98f;
        return Fade(object, 10);
    } else {
        object.scale.x += 0.2f;
        if (object.scale.x > 1) {
            object.scale.x = 1;
        }
        object.scale.y = object.scale.x;
    }
    return true;
}

__forceinline bool RisingPillar(Object& object, float height, float step, int count, int spread) {
    if (object.collision == AttackObject::kClashCanceled) {
        return false;
    }
    if (object.action_values[0] <= object.scale.x * height) {
        object.action_values[0] += step;
        object.position.x += Cos(-object.parameters[0]) * step * object.direction;
        object.position.y += Sin(-object.parameters[0]) * step;
    } else {
        object.collision_limit = 0;
    }
    if (object.sequence_time >= object.parameters[1]) {
        for (int i = 0; i < count; ++i) {
            float args[3] = {-static_cast<float>(RandomRange(180)), RandomRange(10) + 10.0f,
                             8.0f + (RandomRange(100) < 50)};
            object.Spawn(851, object.position.x + 20 - RandomRange(40),
                         object.position.y + RandomRange(spread),
                         object.direction, 1, args, 3);
        }
        return false;
    }
    return true;
}

__forceinline void PillarPair(Object& object) {
    float args[3];
    args[1] = 30;
    args[2] = 5;
    args[0] = -85.0f - RandomRange(10);
    float depth = RandomRange(40) - 20.0f;
    object.Spawn(851, object.position.x + RandomRange(150) - 75,
                 object.position.y + depth - 120, object.direction, 1 - 2 * (depth > 0), args, 3);
    args[2] = 6;
    args[0] = -85.0f - RandomRange(10);
    depth = RandomRange(20) - 10.0f;
    object.Spawn(851, object.position.x + RandomRange(100) - 50,
                 object.position.y + depth - 240, object.direction, 1 - 2 * (depth > 0), args, 3);
    args[1] = RandomRange(5) * 0.1f + 1;
    args[2] = RandomRange(4) + 11.0f;
    depth = RandomRange(10) - 5.0f;
    object.Spawn(851, object.position.x + RandomRange(100) - 50,
                 object.position.y + depth, object.direction, 1, args, 3);
}

__forceinline void PairedIce(Object& object, float* args, float index, short action) {
    args[0] = index * 20;
    args[1] = 10;
    args[2] = 5;
    object.Spawn(action, object.position.x + Cos(-args[0]) * 80 * object.direction,
                 object.position.y + Sin(-args[0]) * 20, object.direction, 1, args, 3);
    args[2] = 4;
    object.Spawn(action, object.position.x + Cos(-args[0]) * 80 * object.direction,
                 object.position.y + Sin(-args[0]) * 20, object.direction, 1, args, 3);
}

__forceinline bool OutsideBlizzard(const Object& object) {
    return object.position.x > 1380 || object.position.x < -100 ||
           object.position.y < -300 || object.position.y > 800;
}

__forceinline void TurnCrystal(Object& object) {
    object.rotation.x = RandomRange(60) - 30.0f;
    object.rotation.y = RandomRange(60) - 30.0f;
    object.SetSequence(7);
}

__forceinline void BlizzardShard(Object& object, float* args, float& radius, bool first) {
    args[0] = static_cast<float>(RandomRange(360));
    if (first) {
        args[1] = 0;
    }
    args[2] = 8.0f + (RandomRange(10) > 5);
    radius = object.scale.x * 60 - RandomRange(50);
    object.Spawn(854, object.position.x + Cos(-args[0]) * radius * object.direction,
                 object.position.y + Sin(-args[0]) * radius, object.direction, 1, args, 3);
}

__forceinline bool IceOrbit(Object& object, short action) {
    float args[3];
    StartMotion(object);
    if (object.sequence_time % 6 == 0) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(3) + 1.0f;
        args[2] = 2;
        object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence_time % 12 == 0) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(10) + 8.0f;
        args[2] = 10.0f + (RandomRange(10) > 4);
        object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence_time % 15 == 0) {
        args[0] = 0;
        args[1] = 0;
        args[2] = 7;
        object.SpawnChild(852, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence_time % 3 == 0 && object.action_values[0] <= (action == 852 ? 56 : 36) &&
        (action == 855 || object.sequence_time >= 15)) {
        PairedIce(object, args, object.action_values[0], action);
        ++object.action_values[0];
    }
    if (object.sequence_time == (action == 852 ? 180 : 120)) {
        if (action == 852) {
            object.fighter->PlayCharacterSound(15);
        }
        for (float i = 0; i < 18; ++i) {
            PairedIce(object, args, i, action);
        }
        return false;
    }
    return true;
}

__forceinline void EllipseParticle(Object& object, bool large) {
    float args[3];
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = RandomRange(75) + 25.0f;
    args[2] = large ? 10.0f + (RandomRange(100) >= 50) : 1.0f;
    object.SpawnChild(856, object.position.x, object.position.y, object.direction,
                      1 - 2 * (Sin(args[0]) >= 0), args, 3);
}

__forceinline void OrbitParent(Object& object, float* const& values, Object* const& parent) {
    values[0] += object.action_values[0];
    object.position.x = parent->position.x +
        parent->scale.x * values[1] * Cos(-values[0]) * object.direction;
    object.position.y = parent->position.y +
        parent->scale.y * values[1] * Sin(-values[0]);
    object.layer = 1 - 2 * (Sin(values[0]) >= 0);
}

__forceinline bool SlowChip(Object& object) {
    StartMotion(object);
    object.parameters[1] *= 0.95f;
    if (object.parameters[1] < 1) {
        object.parameters[1] = 1;
    }
    return object.parameters[1] != 1 || Fade(object, 10);
}

__forceinline void ChipBurst(Object& object) {
    if (!object.sequence && EnteredFrame(object, 1)) {
        float args[3];
        for (int i = 0; i < 16; ++i) {
            args[0] = -static_cast<float>(RandomRange(160)) - 10;
            args[1] = RandomRange(4) + 10.0f;
            args[2] = 1.0f + (RandomRange(100) > 50);
            object.Spawn(858, object.position.x + (Cos(-args[0]) * 135 + 200) * object.direction,
                         object.position.y, object.direction, 1, args, 3);
        }
        args[2] = 4;
        for (float i = 0; i < 8; ++i) {
            args[0] = i * 45 + 22.5f;
            args[1] = RandomRange(4) + 16.0f;
            object.Spawn(858, object.position.x + (Cos(-args[0]) * 80 + 200) * object.direction,
                         object.position.y + Sin(-args[0]) * 15, object.direction,
                         1 - 2 * (-Sin(-args[0]) >= 0), args, 3);
        }
        args[2] = 5;
        object.Spawn(858, object.position.x + 200 * object.direction, object.position.y,
                     object.direction, -1, args, 3);
    }
}

__forceinline void AimBeam(Object& object) {
    if (object.parameters[0] > 0) {
        if (object.fighter->direction * object.fighter->input.horizontal > 0 &&
            object.parameters[0] >= 15) {
            --object.parameters[0];
            if (object.parameters[0] < 15) {
                object.parameters[0] = 15;
            }
        }
        if (object.fighter->direction * object.fighter->input.horizontal < 0 &&
            object.parameters[0] <= 75) {
            ++object.parameters[0];
            if (object.parameters[0] >= 75) {
                object.parameters[0] = 75;
            }
        }
    }
    if (object.parameters[0] < 0) {
        if (object.fighter->direction * object.fighter->input.horizontal > 0 &&
            object.parameters[0] <= -15) {
            ++object.parameters[0];
            if (object.parameters[0] >= -15) {
                object.parameters[0] = -15;
            }
        }
        if (object.fighter->direction * object.fighter->input.horizontal < 0 &&
            object.parameters[0] >= -75) {
            --object.parameters[0];
            if (object.parameters[0] <= -75) {
                object.parameters[0] = -75;
            }
        }
    }
    object.rotation.z = object.parameters[0];
}

} // namespace chirno_objects
