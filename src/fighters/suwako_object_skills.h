#pragma once

#include "fighters/suwako_object_motion.h"

namespace suwako_objects {

__forceinline void WaterSpray(Object& object, float angle, int spread, int speed, short action = 810) {
    float args[3];
    args[0] = angle - RandomRange(spread);
    args[1] = static_cast<float>(RandomRange(speed));
    args[2] = 2;
    object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void GrowJet(Object& object, bool story) {
    if (story) {
        object.scale.x += 0.07f;
        if (object.scale.x > 1) {
            object.scale.x = 1;
        }
        object.scale.y = object.scale.x;
        return;
    }
    object.scale.x += object.parameters[1] * 0.07f;
    if (object.scale.x > object.parameters[1]) {
        object.scale.x = object.parameters[1];
    }
    object.scale.y = object.scale.x;
}

__forceinline bool ReplaceTrap(Object& object) {
    if (object.fighter->action >= 505 && object.fighter->action <= 509 && !object.fighter->sequence &&
        !object.fighter->frame) {
        float args[3];
        for (int i = 0; i < 10; ++i) {
            args[0] = -static_cast<float>(RandomRange(180));
            args[1] = RandomRange(20) + 10.0f;
            args[2] = 2;
            object.Spawn(811, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
        return true;
    }
    return false;
}

__forceinline void SpringTrap(Object& object, bool triggered) {
    float args[3] = {0, 0, triggered ? 7.0f : 3.0f};
    if (triggered) {
        if (object.fighter->skill_levels[4] >= 2) {
            args[2] = 8;
        }
        if (object.fighter->skill_levels[4] >= 4) {
            args[2] = 9;
        }
    }
    object.Spawn(811, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 4;
    object.Spawn(811, object.position.x, object.position.y, object.direction, -1, args, 3);
    for (int i = 0; i < (triggered ? 10 : 20); ++i) {
        args[0] = -45.0f - RandomRange(90);
        args[1] = RandomRange(20) + 10.0f;
        args[2] = 2;
        object.Spawn(811, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline bool SpreadSplash(Object& object, bool blue, bool green_first = false) {
    object.scale.x += 0.03f;
    object.action_values[0] -= 0.0025f;
    if (object.action_values[0] <= -0.025f) {
        object.action_values[0] = -0.025f;
    }
    if (object.scale.y > 0.1f) {
        object.scale.y += object.action_values[0];
        if (object.scale.y <= 0.1f) {
            object.scale.y = 0.1f;
        }
    } else {
        object.scale.y *= 0.98f;
    }
    if (object.action_values[0] < 0) {
        object.action_values[1] += 0.0015f;
        object.scale.x += object.action_values[1];
        if (blue) {
            if (!Fade(object, 15)) {
                return false;
            }
            if (green_first) {
                object.channels.green -= 15;
                object.channels.red -= 15;
            } else {
                object.channels.red -= 15;
                object.channels.green -= 15;
            }
            return true;
        }
        return Fade(object, 7);
    }
    return true;
}

__forceinline void SplitRain(Object& object, bool landed, short action = 812, bool heavy = false) {
    float args[3];
    args[0] = 0;
    if (landed) {
        args[1] = object.scale.x;
        args[2] = heavy ? 6.0f : 3.0f;
        object.Spawn(action, object.position.x, object.GroundHeight(), object.direction, 1, args, 3);
    }
    args[1] = 6;
    args[2] = landed ? (heavy ? 5.0f : 1.0f) : 2.0f;
    object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    if (!landed) {
        args[2] = heavy ? 5.0f : 1.0f;
    }
    for (int i = 0; i < 2; ++i) {
        args[0] = -10.0f - RandomRange(160);
        object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline bool FollowDive(Object& object, bool spin) {
    if (object.fighter->action < 525 || object.fighter->action > 529) {
        return false;
    }
    if (spin) {
        object.rotation.z += 22.5f;
    }
    if (object.fighter->sequence > 1) {
        return false;
    }
    object.direction = object.fighter->direction;
    object.position.x = object.fighter->position.x + object.direction * object.fighter->attack_frame->effect_x;
    object.position.y = object.fighter->position.y - object.fighter->attack_frame->effect_y;
    return true;
}

__forceinline void ReleaseLight(Object& object) {
    object.fighter->PlayCharacterSound(33);
    float args[3] = {-Atan2(object.opponent->position.y + 100 - object.position.y,
                            object.direction * (object.opponent->position.x - object.position.x)),
                     5, 4};
    object.Spawn(817, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[1] = 0.1f;
    args[2] = 3;
    object.Spawn(817, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 1;
    object.Spawn(817, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline bool FadeLight(Object& object) {
    object.parameters[1] *= 0.9f;
    object.scale.y = object.scale.x *= 0.9f;
    if (object.scale.x < 0.5f && !Fade(object, 15)) {
        return false;
    }
    return true;
}

__forceinline void TrailLight(Object& object) {
    float args[4] = {object.parameters[0], object.scale.x, 5, object.sequence_time * 6.0f};
    object.Spawn(817, object.position.x, object.position.y, object.direction, 1, args, 4);
}

__forceinline void OrbitSpark(Object& object, unsigned chance) {
    if (RandomRange(100) < chance) {
        float args[3] = {static_cast<float>(RandomRange(360)), RandomRange(30) * 0.1f, 6};
        object.Spawn(821, object.position.x + 20 - RandomRange(40), object.position.y + 20 - RandomRange(40),
                     object.direction, 1, args, 3);
    }
}

__forceinline void ScatterSparks(Object& object, int fragments, int sparks, bool ricochet) {
    float args[3];
    for (int i = 0; i < fragments; ++i) {
        args[0] = -static_cast<float>(RandomRange(180));
        args[1] = RandomRange(4) + 10.0f;
        args[2] = 2.0f + (RandomRange(100) >= 50);
        object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    for (int i = 0; i < sparks; ++i) {
        args[0] = -static_cast<float>(RandomRange(180));
        args[1] = RandomRange(4) + 10.0f;
        args[2] = 6;
        object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (ricochet && object.position.y <= object.GroundHeight() && object.fighter->skill_levels[6] >= 3) {
        for (float i = 0; i < 2; ++i) {
            args[0] = RandomRange(10) - (i * 15 + 50);
            args[1] = RandomRange(7) + 15.0f;
            args[2] = 7.0f + (RandomRange(100) >= 50);
            object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
    }
}

__forceinline void WaveSpray(Object& object, bool wide) {
    if (object.sequence_time % 3 == 0) {
        float args[3] = {-36.0f - RandomRange(60), RandomRange(10) + 5.0f, 3.0f + (RandomRange(10) > 5)};
        object.Spawn(989, object.position.x + object.direction * (RandomRange(200) + 20.0f), object.position.y,
                     object.direction, 1, args, 3);
    }
    if (object.sequence_time % 2 == 0) {
        float args[3] = {static_cast<float>(RandomRange(360)), RandomRange(2) + 2.0f, 2};
        if (wide) {
            object.Spawn(989, object.position.x + object.direction * (150.0f - RandomRange(250)),
                         object.position.y + 15 - RandomRange(30), object.direction, 1 - 2 * (Sin(args[0]) > 0),
                         args, 3);
        } else {
            object.Spawn(989, object.position.x + object.direction * 150, object.position.y, object.direction,
                         1 - 2 * (Sin(args[0]) > 0), args, 3);
        }
    }
}

__forceinline void CurseParticles(Object& object, bool burst) {
    if (burst) {
        object.fighter->PlayCharacterSound(51);
    }
    float args[3];
    for (int i = 0; i < (burst ? 8 : 2); ++i) {
        args[0] = burst ? 45.0f - RandomRange(270) : static_cast<float>(RandomRange(360));
        args[1] = RandomRange(burst ? 8 : 4) + 4.0f;
        args[2] = RandomRange(3) + 1.0f;
        object.Spawn(825, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void ExtendCurse(Suwako& fighter, int time) {
    if (fighter.curse_time < time) {
        fighter.curse_time = time;
    }
}

__forceinline void CurseOnContact(Object& object) {
    if (object.collision == AttackObject::kBlocked) {
        object.collision_limit = 0;
    }
    if (object.collision != AttackObject::kNoContact && ++object.action_data[1] >= 5) {
        object.action_data[1] = 0;
        object.collision = AttackObject::kNoContact;
        object.action_data[2] = 0;
    }
    if (!object.action_data[2]) {
        int time = 0;
        if (object.collision == AttackObject::kHitContact) {
            object.fighter->curse_type = RandomRange(3) + 1;
            time = (object.fighter->skill_levels[3] + 5) * 60;
            object.action_data[2] = 1;
        }
        if (object.collision == AttackObject::kBlocked || object.collision == AttackObject::kArmoredHit) {
            object.fighter->curse_type = RandomRange(3) + 1;
            time = object.fighter->skill_levels[3] * 30;
            object.action_data[2] = 1;
        }
        ExtendCurse(*object.fighter, time);
    }
}

__forceinline void CurseField(Object& object) {
    if (object.fighter->IsHit()) {
        object.action_data[0] = 1;
    }
    if (!object.action_data[0]) {
        int time = 0;
        if (object.opponent->position.y <= 100 &&
            fabs(object.opponent->position.x - object.position.x) <= object.scale.x * 100) {
            object.fighter->curse_type = static_cast<int>(object.parameters[0]);
            float movement = 0.8f - object.fighter->skill_levels[7] * 0.1f;
            if (!object.opponent->IsHit()) {
                object.opponent->movement_scale.x = movement;
            }
            time = (object.fighter->skill_levels[7] + 1) * 10;
        }
        ExtendCurse(*object.fighter, time);
        if (object.sequence_time >= object.fighter->skill_levels[7] * 60 + 200) {
            object.action_data[0] = 1;
        }
    }
}

__forceinline bool DriftSpray(Object& object) {
    if (object.sequence_time >= 30) {
        if (!Fade(object, 20)) {
            return false;
        }
        object.speed.y -= 0.3f;
    } else {
        StartMotion(object);
        object.parameters[1] *= 0.8f;
        if (object.parameters[1] < 1) {
            object.parameters[1] = 0;
        }
    }
    Move(object);
    return true;
}

__forceinline bool BounceSpray(Object& object, float gravity = 0.5f) {
    object.rotation.z += object.action_values[0];
    object.speed.y -= gravity;
    if (object.speed.y < 0 && object.position.y <= object.GroundHeight()) {
        object.action_data[0] = 1;
        object.collision_limit = 0;
        object.speed.y *= -0.85f;
    }
    if (object.sequence_time >= 30) {
        object.action_data[0] = 1;
        object.collision_limit = 0;
    }
    if (object.action_data[0] && !Fade(object, 7)) {
        return false;
    }
    Move(object);
    return true;
}

__forceinline bool SpinSpray(Object& object) {
    if (!Fade(object, 5)) {
        return false;
    }
    Grow(object, 0.015f);
    ObjectMotion::Accumulate(object.rotation.z, object.action_values[0]);
    object.action_values[0] *= 0.92f;
    StartMotion(object);
    object.parameters[1] *= 0.94f;
    MoveShallow(object);
    return true;
}

}  // namespace suwako_objects
