#pragma once

#include "fighters/komachi_object_motion.h"

#include <cmath>

namespace komachi_objects {

__forceinline void TrailWisp(Object& object, bool airborne) {
    if (object.sequence_time % 3 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), RandomRange(20) * 0.1f, 2};
        // The horizontal displacement wraps as unsigned before converting to float.
        object.Spawn(810, object.position.x + (RandomRange(100) - 50),
                     airborne ? object.position.y + 25 - RandomRange(50) : object.position.y,
                     object.direction, 1, args, 3);
    }
}

__forceinline void BurstWisp(Object& object, short id = 810, float sequence = 3) {
    for (float i = 0; i < 8; ++i) {
        float args[3];
        args[0] = RandomRange(40) + i * 45;
        args[1] = RandomRange(150) * 0.01f + 15;
        args[2] = sequence;
        object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void WispPair(Object& object, float* args, float spread) {
    args[0] = -90 + spread;
    if (spread == 20) {
        args[1] = 0;
    }
    args[2] = 4;
    object.Spawn(810, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[0] = -90 - spread;
    args[2] = 4;
    object.Spawn(810, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void RaiseWisps(Object& object) {
    if (object.fighter->skill_levels[0] <= 2) {
        float args[] = {-90, 0, 1};
        object.Spawn(810, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.fighter->skill_levels[0] == 3) {
        float args[3];
        WispPair(object, args, 20);
    }
    if (object.fighter->skill_levels[0] == 4) {
        float args[3];
        WispPair(object, args, 20);
        WispPair(object, args, 40);
    }
}

__forceinline bool Rise(Object& object, bool angled) {
    object.CheckGraze(5);
    TrailWisp(object, true);
    if (object.collision) {
        BurstWisp(object);
        --object.lifetime;
        return false;
    }
    object.parameters[1] = Sin(static_cast<float>(object.sequence_time * 6)) * 3 + 5;
    ObjectSetup::StartMotion(object);
    if (angled) {
        object.action_values[0] *= 0.98f;
        object.speed.x *= object.action_values[0];
    }
    return true;
}

__forceinline bool WispGlow(Object& object) {
    object.parameters[1] *= 0.9f;
    ObjectSetup::StartMotion(object);
    if (object.sequence_time >= object.action_data[0]) {
        object.scale.y = object.scale.x *= 0.98f;
        if (!Fade(object, 5)) {
            return false;
        }
    }
    return true;
}

__forceinline void TrailShade(Object& object) {
    if (object.sequence_time % 2 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), RandomRange(20) * 0.1f, 3};
        object.Spawn(812, object.position.x + (RandomRange(100) - 50),
                     object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void DropSpirit(Object& object) {
    float args[3];
    SpiritShards(object, 815, args, 2);
    args[0] = object.speed.x;
    args[1] = object.speed.y;
    args[2] = 0;
    object.Spawn(826, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline bool SpiritGravity(Object& object, float fall_limit) {
    if (object.SpawnOnHit(0, 2, 5)) {
        float args[3];
        SpiritShards(object, 815, args, 2);
        --object.lifetime;
        return false;
    }
    if (object.TriggerSpirit()) {
        --object.lifetime;
        return false;
    }
    object.speed.y -= 0.5f;
    if (object.speed.y < fall_limit) {
        object.speed.y = fall_limit;
    }
    object.CheckGraze(10);
    object.CheckCancel(4);
    return true;
}

__forceinline void DriftSpark(Object& object) {
    object.position.x += object.direction * object.speed.x;
    object.position.y += object.speed.y * 0.25f;
}

__forceinline bool RingSpark(Object& object) {
    ObjectSetup::StartMotion(object);
    object.parameters[1] *= 0.9f;
    object.scale.y = object.scale.x *= 0.99f;
    if (!FadeBeforeZero(object, 10)) {
        return false;
    }
    Move(object);
    return true;
}

__forceinline bool RingSpirit(Object& object) {
    if (object.sequence_time % 10 == 0) {
        float args[] = {0, 0, 5};
        object.Spawn(820, object.position.x + (RandomRange(50) - 25.0f),
                     object.position.y + (RandomRange(50) - 25.0f),
                     object.direction, -1, args, 3);
    }
    if (object.SpawnOnHit(0, 1, 1)) {
        float args[3];
        SpiritShards(object, 815, args, 2);
        --object.lifetime;
        return false;
    }
    if (object.TriggerSpirit()) {
        --object.lifetime;
        return false;
    }
    object.speed.y += 0.05f;
    if (object.collision || object.sequence_time >= 30) {
        float args[3];
        SpiritShards(object, 815, args, 2);
        --object.lifetime;
        return false;
    }
    Move(object);
    return true;
}

__forceinline void StartBarrier(Object& object) {
    float args[] = {object.parameters[0], 0, 1};
    object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    for (int i = 0; i < 480; i += 60) {
        args[0] = i + 30.0f + RandomRange(30);
        args[1] = 10;
        args[2] = 2;
        if (args[0] >= 0 && args[0] <= 180) {
            object.Spawn(817, object.position.x, object.position.y, object.direction, 1, args, 3);
        } else {
            object.Spawn(817, object.position.x, object.position.y, object.direction, -1, args, 3);
        }
    }
}

__forceinline void BarrierLayers(Object& object, short id, float angle) {
    float args[] = {angle, 0, 2};
    object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 3;
    object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline bool EndBarrier(Object& object) {
    if (!Fade(object, 5)) {
        return false;
    }
    object.scale.x *= 0.98f;
    return true;
}

__forceinline bool Barrier(Object& object, bool overlay) {
    object.action_values[0] += overlay ? 8 : 2;
    object.action_values[0] += (object.parameters[0] - object.scale.x) * (overlay ? 30 : 10);
    object.SetUV(0, object.action_values[0]);
    if (!object.action_data[0] &&
        (object.sequence_time >= (object.fighter->skill_levels[6] + 6) * 30 ||
         (!object.fighter->sequence && !object.fighter->frame &&
          (object.fighter->action == 545 || object.fighter->action == 546)))) {
        object.action_data[0] = 1;
    }
    if (object.action_data[0] == 1) {
        if (!EndBarrier(object)) {
            return false;
        }
    } else if (!overlay && std::fabs(object.position.x - object.opponent->position.x) <= object.scale.x * 50) {
        object.opponent->movement_scale.x = 0.2f;
    }
    return true;
}

__forceinline void ReleaseSpirit(Object& object, short id, bool leave_spirit) {
    float args[3];
    SpiritShards(object, id, args);
    if (leave_spirit) {
        args[0] = object.speed.x;
        args[1] = object.speed.y;
        args[2] = 0;
        object.Spawn(826, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void WaveTrail(Object& object) {
    object.scale.y = object.scale.x = Sin(static_cast<float>(object.sequence_time * 3)) * 0.2f + 1;
    ObjectSetup::StartMotion(object);
    object.action_values[0] += object.direction * object.speed.x;
    object.action_values[1] += object.speed.y;
    object.action_values[2] = Sin(static_cast<float>(object.sequence_time * 4)) *
                              static_cast<float>(object.sequence_time * 0.75f);
    object.position.x = object.action_values[0] +
        object.direction * (Cos(-object.parameters[0] - 90) * object.action_values[2]);
    object.position.y = object.action_values[1] +
        Sin(-object.parameters[0] - 90) * object.action_values[2];
}

__forceinline bool DriftSpirit(Object& object, int duration) {
    if (object.SpawnOnHit(0, 0, 0)) {
        --object.lifetime;
        return false;
    }
    if (object.sequence_time >= duration) {
        if (!Fade(object, 10)) {
            return false;
        }
    } else if (object.TriggerSpirit()) {
        --object.lifetime;
        return false;
    }
    object.scale.y = object.scale.x *= 0.995f;
    object.parameters[0] *= 0.95f;
    object.parameters[1] *= 0.95f;
    object.position.x += object.direction * object.parameters[0];
    object.position.y += object.speed.y + object.parameters[1];
    return true;
}

__forceinline bool SpiritField(Object& object, int duration) {
    if (object.sequence_time < duration) {
        object.CheckGraze(0);
        return true;
    }
    object.collision_limit = 0;
    object.scale.y = object.scale.x *= 0.95f;
    return Fade(object, 10);
}

__forceinline void GatherSpirit(Object& object) {
    if ((object.position.y - object.fighter->position.y - 100) * (object.position.y - object.fighter->position.y - 100) +
            (object.position.x - object.fighter->position.x) * (object.position.x - object.fighter->position.x) >=
        22500) {
        object.parameters[1] += 0.025f;
        if (object.parameters[1] >= 4) {
            object.parameters[1] = 4;
        }
    } else {
        object.parameters[1] -= 0.05f;
        if (object.parameters[1] < 0) {
            object.parameters[1] = 0;
        }
    }
    object.parameters[0] = -Atan2(object.fighter->position.y + 100 - object.position.y,
                                  object.fighter->position.x - object.position.x);
    ObjectSetup::StartMotion(object);
    object.position.x += object.speed.x;
    object.position.y += object.speed.y;
}

__forceinline void FollowOpponent(Object& object) {
    object.scale.y = object.scale.x = Sin(static_cast<float>(object.sequence_time * 3)) * 0.2f + 1;
    if (object.direction * (object.position.x - object.opponent->position.x) < 0) {
        object.speed.x += 0.2f;
        if (object.speed.x > 6) {
            object.speed.x = 6;
        }
    }
    if (object.direction * (object.position.x - object.opponent->position.x) > 0) {
        object.speed.x -= 0.2f;
        if (object.speed.x < -6) {
            object.speed.x = -6;
        }
    }
    if (object.position.y - object.opponent->position.y - 100 > 0) {
        object.speed.y -= 0.2f;
        if (object.speed.y < -6) {
            object.speed.y = -6;
        }
    }
    if (object.position.y - object.opponent->position.y - 100 < 0) {
        object.speed.y += 0.2f;
        if (object.speed.y > 6) {
            object.speed.y = 6;
        }
    }
}

__forceinline void StealSpirit(Object& object, short id) {
    if (object.collision == AttackObject::kHitContact && !object.action_data[0]) {
        float args[] = {0, 0, 2};
        object.Spawn(id, object.opponent->position.x, object.opponent->position.y + 100,
                     object.direction, 1, args, 3);
        object.action_data[0] = 1;
    }
    if (id == 830 && object.collision == AttackObject::kBlocked && !object.action_data[0]) {
        float args[] = {0, 1, 2};
        object.Spawn(830, object.opponent->position.x, object.opponent->position.y + 100,
                     object.direction, 1, args, 3);
        object.action_data[0] = 1;
    }
    object.CheckGraze(0);
}

__forceinline void StopSpirit(Object& object) {
    object.action_data[0] = 1;
    object.speed.x = 0;
    object.speed.y = 0;
}

__forceinline void Heal(Object& object, short id, int amount) {
    object.fighter->PlayCharacterSound(22);
    for (int i = 0; i < 6; ++i) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(8) + 4.0f;
        args[2] = 3;
        object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.fighter->hp > 0) {
        if (object.fighter->hp <= object.fighter->max_hp - amount) {
            object.fighter->hp += static_cast<short>(amount);
        } else {
            object.fighter->hp = object.fighter->max_hp;
        }
    }
}

__forceinline bool HealingSpirit(Object& object, bool spell) {
    if (!object.action_data[0]) {
        if (object.fighter->IsHit()) {
            StopSpirit(object);
            return false;
        }
        if (!spell && object.TriggerSpirit()) {
            --object.lifetime;
            return false;
        }
        if (object.fighter->action == 412 && object.fighter->sequence <= 1) {
            object.parameters[1] += 0.25f;
            if (object.parameters[1] >= 10) {
                object.parameters[1] = 10;
            }
            object.parameters[0] = -Atan2(object.fighter->position.y + 100 - object.position.y,
                                          object.direction * (object.fighter->position.x - object.position.x));
            object.action_values[1] = 0;
            ObjectSetup::StartMotion(object);
        } else {
            object.parameters[1] *= spell ? 0.92f : 0.96f;
            if (object.parameters[1] <= (spell ? 1.0f : 0.5f)) {
                object.parameters[1] = spell ? 1.0f : 0.5f;
            }
            ObjectSetup::StartMotion(object);
            object.action_values[1] += 0.01f;
            if (object.action_values[1] >= (spell ? 2 : 1)) {
                object.action_values[1] = spell ? 2.0f : 1.0f;
            }
            object.speed.y += object.action_values[1];
        }
        if ((object.fighter->position.y + 100 - object.position.y) * (object.fighter->position.y + 100 - object.position.y) +
                (object.fighter->position.x - object.position.x) * (object.fighter->position.x - object.position.x) <=
            10000) {
            Heal(object, spell ? 857 : 830, spell ? 25 : 15);
            --object.lifetime;
            return false;
        }
        if (object.sequence_time >= (spell ? 180 : object.fighter->skill_levels[11] * 60 + 210)) {
            StopSpirit(object);
            return false;
        }
        return true;
    }
    object.scale.y = object.scale.x *= 0.98f;
    return Fade(object, 10);
}

__forceinline bool HealingSpark(Object& object) {
    object.scale.y = object.scale.x *= 0.99f;
    ObjectSetup::StartMotion(object);
    object.parameters[1] *= 0.97f;
    return Fade(object, 10);
}

__forceinline bool FieldGlow(Object& object) {
    object.parameters[1] *= 0.8f;
    if (object.parameters[1] <= 0.001f) {
        object.parameters[1] = 0.001f;
    }
    object.scale.y = object.scale.x += object.parameters[1];
    return Fade(object, 6);
}

} // namespace komachi_objects
