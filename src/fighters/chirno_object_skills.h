#pragma once

#include "fighters/chirno_object_motion.h"

namespace chirno_objects {

__forceinline bool Rise(Object& object, float& scale_step, float height, float step, float shrink) {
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
        scale_step = object.scale.x * shrink;
        object.scale.y = object.scale.x = scale_step;
        return Fade(object, 7);
    }
    return true;
}

__forceinline void Icicles(Object& object, float& flake, float* args, float count,
                           int spread, float base, float spacing, int depth, float height) {
    for (flake = 0; flake < count; ++flake) {
        args[0] = -85.0f - RandomRange(10);
        float offset = RandomRange(depth) - depth * 0.5f;
        object.Spawn(811, object.position.x + RandomRange(spread) - base + flake * spacing,
                     object.position.y + offset - height, object.direction,
                     1 - 2 * (offset > 0), args, 3);
    }
}

__forceinline void TriggerTrap(Object& object, float& flake, bool sound) {
    if (sound) {
        object.fighter->PlayCharacterSound(7);
    }
    float args[3];
    args[1] = 30;
    args[2] = 5;
    Icicles(object, flake, args, 6, 100, 175, 50, 40, 120);
    args[2] = 6;
    Icicles(object, flake, args, 3, 60, 130, 100, 20, 240);
    args[2] = 11;
    object.Spawn(811, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline bool Rolling(const Chirno* player) {
    return player->action == 520 || player->action == 521;
}

__forceinline void RollingContact(Object& object) {
    if (object.collision != AttackObject::kNoContact && object.collision_limit > 0) {
        if (++object.action_data[1] > 15) {
            object.action_data[1] = 0;
            object.collision = AttackObject::kNoContact;
        }
        object.fighter->collision = object.collision;
    }
}

__forceinline void FollowSlope(Object& object) {
    if (object.position.y - object.scale.y * 50 > object.GroundHeight()) {
        object.speed.y -= 0.5f;
    }
    if (object.position.y - object.scale.y * 50 <= object.GroundHeight() &&
        object.position.y - object.scale.y * 50 + 5 >= object.GroundHeight()) {
        object.position.y = object.GroundHeight() + object.scale.y * 50;
        object.speed.y = 0;
    }
}

__forceinline bool CarriedIce(Object& object, float& flake, Chirno* player, short action) {
    float args[3];
    if (player->action < 525 || player->action > 528) {
        BreakSnowball(object, flake, action, args, true);
        return false;
    }
    if (player->sequence == 1) {
        object.position.x = player->position.x;
        object.position.y = player->position.y;
        if (object.sequence_time % 2 == 0) {
            SnowballTrail(object, action, args);
        }
        return true;
    }
    BreakSnowball(object, flake, action, args, true);
    return false;
}

__forceinline void GroundSpikes(Object& object, char level) {
    int last = -1;
    if (level >= 1) {
        last = 1;
    }
    if (level >= 3) {
        last = 2;
    }
    if (level >= 4) {
        last = 3;
    }
    if (object.action_data[0] <= last) {
        ++object.action_data[0];
        float args[3] = {0, 25, 11};
        object.Spawn(820, object.position.x + object.direction *
                         (RandomRange(10) + 25.0f + object.action_data[0] * 70.0f),
                     object.position.y - 150, object.direction, 1, args, 3);
        object.Spawn(820, object.position.x - object.direction *
                         (RandomRange(10) + 25.0f + object.action_data[0] * 70.0f),
                     object.position.y - 150, object.direction, 1, args, 3);
    }
}

__forceinline void OrbTrail(Object& object, float* args) {
    if (object.sequence_time % 10 == 0) {
        args[0] = -static_cast<float>(RandomRange(360));
        args[1] = 0;
        args[2] = 6;
        object.Spawn(821, object.position.x + Cos(-args[0]) * 50 * object.direction,
                     object.position.y + Sin(-args[0]) * 50, object.direction, 1, args, 3);
    }
    if (object.sequence_time % 2 == 0) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(50) * 0.01f + 0.75f;
        args[2] = 2;
        object.SpawnChild(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence_time % 15 == 0) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = 0;
        args[2] = 1;
        object.SpawnChild(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void OrbRing(Object& object, float* args) {
    object.fighter->PlayCharacterSound(15);
    int count = 12;
    if (object.fighter->skill_levels[6] >= 2) {
        count = 14;
    }
    if (object.fighter->skill_levels[6] >= 3) {
        count = 15;
    }
    if (object.fighter->skill_levels[6] >= 4) {
        count = 16;
    }
    for (float i = 0; i < count; ++i) {
        args[0] = i * (360 / count) + 180 / count;
        args[1] = 25;
        args[2] = 3;
        object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void FollowOrb(Object& object) {
    object.position.x = object.linked_parent->position.x +
                        object.direction * object.linked_parent->speed.x;
    object.position.y = object.linked_parent->position.y + object.linked_parent->speed.y;
}

__forceinline void FreezeFlakes(Object& object) {
    float args[3] = {static_cast<float>(RandomRange(360)), static_cast<float>(RandomRange(3)), 2};
    object.Spawn(822, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = static_cast<float>(RandomRange(6));
    args[2] = 3;
    object.Spawn(822, object.position.x + RandomRange(100) - 50,
                 object.position.y + RandomRange(100) - 50, object.direction, 1, args, 3);
}

__forceinline void FreezePieces(Object& object, float* args, int count, int speeds, float base,
                                int width, int height) {
    for (int i = 0; i < count; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(speeds) + base;
        args[2] = 8.0f + (RandomRange(100) > 50);
        object.Spawn(822, object.position.x + width * 0.5f - RandomRange(width),
                     object.position.y + RandomRange(height), object.direction, 1, args, 3);
    }
}

__forceinline void BreakFreeze(Object& object) {
    float args[3];
    FreezePieces(object, args, 12, 6, 5, 100, 250);
    FreezePieces(object, args, 6, 4, 3, 60, 200);
}

__forceinline void FallToGround(Object& object) {
    if (object.position.y > object.GroundHeight()) {
        object.speed.y -= 0.5f;
        if (object.position.y + object.speed.y <= object.GroundHeight()) {
            object.position.y = object.GroundHeight();
            object.speed.y = 0;
        }
    }
}

__forceinline void WallImpact(Object& object, Chirno* player) {
    BreakFreeze(object);
    object.opponent->knockback.x = -3;
    object.opponent->knockback.y = 17.5f;
    object.opponent->limit = 100;
    object.opponent->SetAction(77);
    object.fighter->ShakeCamera(8);
    object.fighter->PlayCharacterSound(10);
    object.fighter->CreateEffect(4, object.position.x, object.position.y + 125,
                                 object.direction, 1);
    float damage = 1000;
    if (player->weather == Character::kFastRecharge) {
        damage = 1250;
    }
    damage *= 1 + object.fighter->skill_levels[10] * 0.1f;
    object.ApplyDamage(static_cast<int>(damage), 750, 1, true);
}

__forceinline void BreakLance(Object& object) {
    for (float i = 0; i < 8; ++i) {
        float args[3] = {static_cast<float>(RandomRange(360)), RandomRange(5) + 5.0f,
                         8.0f + (RandomRange(100) > 50)};
        object.Spawn(826,
                     object.position.x + i * 20 * Cos(-object.parameters[0]) * object.direction,
                     object.position.y + i * 20 * Sin(-object.parameters[0]),
                     object.direction, 1, args, 3);
    }
}

__forceinline bool FadingSpeed(Object& object) {
    StartMotion(object);
    object.parameters[1] *= 0.95f;
    if (object.parameters[1] < 1) {
        object.parameters[1] = 1;
    }
    return object.parameters[1] != 1 || Fade(object, 10);
}

__forceinline void IceFan(Object& object) {
    float args[3];
    for (int i = 0; i < 16; ++i) {
        args[0] = -static_cast<float>(RandomRange(160)) - 10;
        args[1] = RandomRange(4) + 10.0f;
        args[2] = 1.0f + (RandomRange(100) > 50);
        object.Spawn(858, object.position.x + object.direction * (200 + Cos(-args[0]) * 135),
                     object.position.y, object.direction, 1, args, 3);
    }
    args[2] = 4;
    for (float i = 0; i < 8; ++i) {
        args[0] = i * 45 + 22.5f;
        args[1] = RandomRange(4) + 16.0f;
        object.Spawn(858, object.position.x + object.direction * (200 + Cos(-args[0]) * 80),
                     object.position.y + Sin(-args[0]) * 15, object.direction,
                     1 - 2 * (-Sin(-args[0]) >= 0), args, 3);
    }
    args[2] = 5;
    object.Spawn(858, object.position.x + object.direction * 200, object.position.y,
                 object.direction, -1, args, 3);
}

} // namespace chirno_objects
