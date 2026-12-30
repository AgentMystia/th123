#pragma once

#include "fighters/reimu_object_spells.h"

namespace reimu_objects {

__forceinline void ReleaseSeal(Object& object) {
    float args[3];
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = 0.2f;
    args[2] = 2;
    if (g_Difficulty == 2) {
        args[2] = 5;
    } else if (g_Difficulty == 3) {
        args[2] = 6;
    }
    object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 3;
    object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 3);
    Retire(object);
}

__forceinline void RisingRings(Object& object) {
    float args[] = {object.parameters[0], 0, 0};
    object.Spawn(901, object.position.x + Cos(-args[0]) * 80 * object.direction,
                 object.position.y + Sin(-args[0]) * 80, object.direction, 1, args, 3);
    args[2] = 1;
    object.Spawn(901, object.position.x + Cos(-args[0]) * 80 * object.direction,
                 object.position.y + Sin(-args[0]) * 80, object.direction, 1, args, 3);
}

__forceinline bool FadeRing(Object& object) {
    if (object.sequence_time > 10) {
        if (!Fade(object, 15)) {
            return false;
        }
        object.collision_limit = 0;
    }
    return true;
}

__forceinline void Spin(Object& object) {
    if (object.sequence_time % 4 == 0) {
        object.rotation.z = static_cast<float>(RandomRange(360));
    }
}

__forceinline void SealOrbit(Object& object) {
    object.direction = object.fighter->direction;
    object.position.x = object.fighter->position.x +
                        Cos(-object.parameters[0]) * object.parameters[1] * object.direction;
    object.position.y = object.fighter->position.y + 100 +
                        Sin(-object.parameters[0]) * object.parameters[1];
}

__forceinline void RotateSeal(Object& object) {
    ObjectMotion::Accumulate(object.parameters[0], object.action_values[0]);
    object.action_values[0] += 0.01f;
    if (object.action_values[0] >= 1) {
        object.action_values[0] = 1;
    }
}

__forceinline void ReleaseOrbVolley(Object& object, int first) {
    float args[] = {object.parameters[0], 0, object.sequence - static_cast<float>(first)};
    object.Spawn(910, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[0] = 0;
    args[1] = 0;
    object.Spawn(890, object.position.x, object.position.y, object.direction, 1, args, 3);
    Retire(object);
}

__forceinline void SealBurst(Object& object) {
    object.fighter->PlayCharacterSound(28);
    float ring[] = {0, 0.5f, object.sequence + 3.0f};
    object.Spawn(910, object.position.x, object.position.y, object.direction, 1, ring, 3);
    for (int i = 0; i < object.action_data[2]; ++i) {
        ring[0] = object.parameters[0] + 5 - RandomRange(10);
        ring[1] = RandomRange(50) * 0.1f + 3;
        ring[2] = object.sequence + 6.0f;
        object.Spawn(910, object.position.x, object.position.y, object.direction, 1, ring, 3);
    }
    object.SetSequence(object.sequence - 3);
    object.collision_limit = 1;
    object.collision = AttackObject::kNoContact;
}

__forceinline int SealResistance() {
    int resistance = 0;
    if (g_Difficulty == 2) {
        resistance = 250;
    } else if (g_Difficulty == 3) {
        resistance = 500;
    }
    return resistance;
}

__forceinline void GrazeBarrier(Object& object) {
    object.CheckGraze(0);
    if (object.collision && ++object.action_data[1] >= 5) {
        object.action_data[1] = 0;
        object.collision = AttackObject::kNoContact;
    }
}

// The two vertical factors deliberately use different coordinates of the
// starting point. Story action 730 tests this product against the radius.
__forceinline void SpreadBand(Object& object) {
    object.action_values[2] += object.parameters[1];
    const float distance =
        (object.opponent->position.x - object.action_values[3]) *
            (object.opponent->position.x - object.action_values[3]) +
        (object.opponent->position.y + 100 - object.action_values[4]) *
            (object.opponent->position.y + 100 - object.action_values[3]);
    if (object.action_values[2] * object.action_values[2] >= distance) {
        ++object.action_data[1];
        if (object.parameters[1] > 3) {
            object.parameters[1] = 3;
        }
        if (object.action_data[1] >= 20) {
            object.action_data[0] = 1;
        }
        object.sequence_time = 0;
    }
    if (object.sequence_time >= 120) {
        object.action_data[0] = 1;
        if (object.parameters[1] > 3) {
            object.parameters[1] = 3;
        }
        object.sequence_time = 0;
    }
}

// The resistance threshold applies separately to the central object and
// to each of the angled copies.
__forceinline bool BarrierLimit(short& resistance) {
    switch (g_Difficulty) {
    case 0:
        resistance = 500;
        break;
    case 1:
        resistance = 1000;
        break;
    case 2:
        resistance = 1100;
        break;
    case 3:
        resistance = 1200;
        break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
    default:
        return false;
#endif
    }
    return true;
}

__forceinline void AlignBarrier(Object& object) {
    object.position.x = object.fighter->position.x +
                        object.direction * object.fighter->attack_frame->effect_x;
    object.position.y = object.fighter->position.y - object.fighter->attack_frame->effect_y;
}

__forceinline void BarrierPair(Object& object, float angle) {
    float args[] = {object.parameters[0] + angle, 3, 3};
    object.Spawn(930, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[0] = object.parameters[0] - angle;
    object.Spawn(930, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void LaunchBarrier(Object& object) {
    object.action_data[0] = 1;
    object.TurnTowardOpponent(0, 180, 100);
    object.fighter->PlayCharacterSound(12);
    object.SetVelocity(object.parameters[0], 3);
    if (g_Difficulty == 2 || g_Difficulty == 3) {
        BarrierPair(object, 30);
        if (g_Difficulty == 3) {
            BarrierPair(object, 60);
        }
    }
}

__forceinline void EndBarrier(Object& object) {
    object.action_data[0] = 2;
    object.collision_limit = 0;
}

__forceinline void AdvanceBarrier(Object& object) {
    Move(object);
    if (object.position.x >= kStageWidth + 300 || object.position.x <= -300 ||
        object.position.y > 1280 || object.position.y < -500) {
        Retire(object);
        return;
    }
    AdvanceLifetime(object);
}

__forceinline void EndOrnament(Object& object) {
    Retire(object);
    object.fighter->entrance_effect_spawned = 0;
}

__forceinline void Gather(Object& object) {
    object.position.x = object.action_values[1] +
                        Cos(-object.parameters[0]) * object.parameters[1] * object.direction;
    object.position.y = object.action_values[2] + Sin(-object.parameters[0]) * object.parameters[1];
}

__forceinline void GuardPoint(Object& object, int height) {
    object.position.x = object.fighter->position.x + object.direction * 57;
    object.position.y = object.fighter->position.y + height;
}

__forceinline void LaunchEntrance(Object& object) {
    object.speed.x = 15;
    object.speed.y = 15;
    object.gravity.y = 0.2f;
}

} // namespace reimu_objects
