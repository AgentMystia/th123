#pragma once

#include "fighters/sanae_object_motion.h"

namespace sanae_objects {

// The field ends when the fighter starts another skill, or repeats the
// opening frame of the same one.
__forceinline bool CancelField(const Object& object) {
    return object.fighter->action >= 500 && object.fighter->action <= 699 &&
           (object.fighter->action > 504 ||
            (!object.fighter->sequence && !object.fighter->frame));
}

__forceinline void FieldBox(Object& object) {
    object.SetExtraBox(static_cast<int>(-100 * object.scale.x),
                       static_cast<int>(30 * object.scale.y),
                       static_cast<int>(100 * object.scale.x),
                       static_cast<int>(-30 * object.scale.y), 0, 0, 0);
    object.CheckGraze(10);
}

__forceinline void ExpandField(Object& object, int limit, bool half = false) {
    object.scale.x += object.action_values[0];
    if (object.scale.x > (half ? object.action_values[1] * 0.5f : object.action_values[1])) {
        object.scale.y = object.scale.x =
            half ? object.action_values[1] * 0.5f : object.action_values[1];
        object.action_data[0] = 1;
        object.collision_limit = static_cast<char>(limit);
        if (object.fighter->skill_levels[0] >= 1) {
            object.collision_limit = static_cast<char>(limit + 1);
        }
        if (object.fighter->skill_levels[0] >= 3) {
            object.collision_limit = static_cast<char>(limit + 2);
        }
        object.sequence_time = 0;
    }
    object.scale.y = object.scale.x;
}

__forceinline void ResetFieldHit(Object& object) {
    if (++object.action_data[1] >= 8) {
        object.action_data[1] = 0;
        object.collision = AttackObject::kNoContact;
    }
}

__forceinline int FieldTime(const Object& object, bool gust = false) {
    int duration = gust ? 30 : 150;
    if (object.fighter->skill_levels[0] >= 1) {
        duration = gust ? 90 : 180;
    }
    if (object.fighter->skill_levels[0] >= 3) {
        duration = gust ? 110 : 210;
    }
    if (object.fighter->skill_levels[0] >= 4) {
        duration = gust ? 120 : 240;
    }
    return duration;
}

__forceinline int SmallFieldTime(const Object& object) {
    int duration = 120;
    if (object.fighter->skill_levels[0] >= 1) {
        duration = 140;
    }
    if (object.fighter->skill_levels[0] >= 2) {
        duration = 160;
    }
    if (object.fighter->skill_levels[0] >= 3) {
        duration = 180;
    }
    return duration;
}

__forceinline void FieldDust(Object& object) {
    if (object.sequence_time % 5 == 0 && object.position.y - object.GroundHeight() <= 200) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(30) * 0.1f + 12;
        args[2] = 2;
        object.Spawn(810, object.position.x + object.direction * (Cos(-args[0]) * (args[1] * 5)),
                     object.GroundHeight() + Sin(args[0]) * args[1], object.direction,
                     1 - 2 * (Sin(-args[0]) > 0), args, 3);
    }
}

__forceinline void MoveField(Object& object) {
    object.parameters[1] *= 0.92f;
    ObjectSetup::StartMotion(object);
    Move(object);
    Wind(object, true);
}

__forceinline void FinishField(Object& object) {
    object.NextSequence();
    object.collision_limit = 0;
}

__forceinline void ChainWave(Object& object) {
    if (object.position.x + object.direction * 80 >= 0 &&
        object.position.x + object.direction * 80 <= kStageWidth && object.parameters[1] >= 0.75f) {
        float args[] = {0, object.parameters[1] - 0.2f, 0};
        object.Spawn(811, object.position.x + object.direction * 80, object.position.y,
                     object.direction, 1, args, 3);
    }
    for (int i = 0; i < 6; ++i) {
        float args[3];
        args[0] = -static_cast<float>(RandomRange(60)) - 60;
        args[1] = RandomRange(10) + 10.0f;
        args[2] = 1;
        object.Spawn(811, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    object.collision_limit = 0;
}

__forceinline bool FollowingOwner(const Object& object) {
    return object.fighter->action >= 510 && object.fighter->action <= 514;
}

__forceinline void LaunchOrb(Object& object) {
    object.parameters[0] =
        -Atan2(object.opponent->position.y + 100 - object.position.y,
               object.direction * (object.opponent->position.x - object.position.x));
    if (object.parameters[0] >= 90) {
        object.parameters[0] = 90;
    }
    if (object.parameters[0] < 20) {
        object.parameters[0] = 20;
    }
    object.parameters[0] = object.parameters[0] + 20 - RandomRange(40);
    object.parameters[1] = RandomRange(100) * 0.1f + object.parameters[3];
    object.collision_limit = 1;
    object.action_data[0] = 1;
    object.channels.alpha = 255;
    object.SetTrail(993, object.scale.x * 10, 15, 1, kBlendAdd);
}

__forceinline void ScaleBox(Object& object, float size) {
    object.SetExtraBox(static_cast<int>(-size * object.scale.x),
                       static_cast<int>(-size * object.scale.y),
                       static_cast<int>(size * object.scale.x),
                       static_cast<int>(size * object.scale.y), 0, 0, 0);
}

__forceinline bool OutsideWide(const Object& object) {
    return object.position.x > kStageWidth + 200 || object.position.x < -200 ||
           object.position.y > 1280 || object.position.y < -400;
}

__forceinline bool RecastFrog(const Object& object) {
    return (object.fighter->action == 520 || object.fighter->action == 521) &&
           !object.fighter->sequence && !object.fighter->frame;
}

__forceinline void FrogPart(Object& object, short id, float* args) {
    object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void FrogRing(Object& object, short id, float* args, float count, float step) {
    for (float i = 0; i < count; ++i) {
        args[0] = i * step;
        object.Spawn(id, object.position.x, object.position.y, object.direction,
                     1 - 2 * (Sin(args[0]) >= 0), args, 3);
    }
}

__forceinline void FrogStars(Object& object, short id, float* args, bool skill) {
    args[0] = static_cast<float>(RandomRange(180));
    args[2] = 14;
    args[1] = 6;
    if (skill && object.fighter->skill_levels[1] == 0) {
        FrogPart(object, id, args);
        args[0] += 180;
        FrogPart(object, id, args);
    }
    if (!skill || object.fighter->skill_levels[1] == 1 || object.fighter->skill_levels[1] == 2) {
        FrogPart(object, id, args);
        args[0] += 120;
        FrogPart(object, id, args);
        args[0] += 120;
        FrogPart(object, id, args);
    }
    if (skill && object.fighter->skill_levels[1] >= 3) {
        FrogPart(object, id, args);
        args[0] += 90;
        FrogPart(object, id, args);
        args[0] += 90;
        FrogPart(object, id, args);
        args[0] += 90;
        FrogPart(object, id, args);
    }
}

// Unlike the debris, the rising frog always faces right.
__forceinline void RisingFrog(Object& object, short id, float* args, float sequence) {
    args[1] = 0;
    args[2] = sequence;
    object.Spawn(id, object.position.x, object.position.y, 1, 1, args, 3);
}

__forceinline void FrogImpact(Object& object, short id, bool skill) {
    const int roll = RandomRange(100);
    if (roll <= 25) {
        object.fighter->PlayCharacterSound(31);
        float args[] = {0, 0.15f, 5};
        FrogPart(object, id, args);
        args[2] = 12;
        FrogPart(object, id, args);
        args[2] = 13;
        args[1] = 30;
        FrogRing(object, id, args, 10, 36);
        RisingFrog(object, id, args, 1);
    } else if (roll <= 50) {
        object.fighter->PlayCharacterSound(32);
        float args[] = {0, 0.15f, 6};
        FrogPart(object, id, args);
        args[2] = 12;
        FrogPart(object, id, args);
        args[2] = 13;
        args[1] = 15;
        FrogRing(object, id, args, 8, 45);
        FrogStars(object, id, args, skill);
        RisingFrog(object, id, args, 2);
    } else if (roll <= 75) {
        object.fighter->PlayCharacterSound(33);
        float args[] = {0, 0.15f, 7};
        FrogPart(object, id, args);
        args[2] = 9;
        FrogPart(object, id, args);
        args[2] = 10;
        args[1] = 15;
        FrogRing(object, id, args, 8, 45);
        RisingFrog(object, id, args, 3);
    } else {
        object.fighter->PlayCharacterSound(34);
        float args[3];
        args[0] = 0;
        args[1] = 0.15f;
        if (skill && object.fighter->skill_levels[1] <= 0) {
            args[2] = 8;
        }
        if (!skill || object.fighter->skill_levels[1] >= 1) {
            args[2] = 16;
        }
        if (skill && object.fighter->skill_levels[1] >= 3) {
            args[2] = 17;
        }
        FrogPart(object, id, args);
        args[2] = 9;
        FrogPart(object, id, args);
        args[2] = 11;
        FrogPart(object, id, args);
        args[2] = 10;
        args[1] = 30;
        FrogRing(object, id, args, 10, 36);
        RisingFrog(object, id, args, 4);
    }
    --object.lifetime;
}

__forceinline void FrogExpand(Object& object) {
    object.scale.y = object.scale.x += object.parameters[1];
    object.parameters[1] *= 0.5f;
}

__forceinline void FrogWithdraw(Object& object) {
    object.action_data[0] = 1;
    object.collision_limit = 0;
}

__forceinline int FrogDuration(const Object& object) {
    int duration = 15;
    if (object.fighter->skill_levels[1] >= 1) {
        duration = 40;
    }
    if (object.fighter->skill_levels[1] >= 3) {
        duration = 50;
    }
    if (object.fighter->skill_levels[1] >= 4) {
        duration = 60;
    }
    return duration;
}

__forceinline bool FrogHoming(Object& object, short id) {
    if (object.SpawnOnHit(0, 2, 4)) {
        --object.lifetime;
        return false;
    }
    object.TurnTowardOpponent(0, 1, 100);
    if (!object.action_data[0]) {
        object.scale.x += 0.075f;
        if (object.scale.x > 1) {
            object.scale.x = 1;
            object.collision_limit = 1;
            object.action_data[0] = 1;
        }
        object.scale.y = object.scale.x;
    } else {
        if (object.sequence_time % 3 == 0) {
            float args[3];
            args[0] = static_cast<float>(RandomRange(360));
            args[1] = RandomRange(5) + 5.0f;
            args[2] = 15;
            FrogPart(object, id, args);
        }
        object.CheckGraze(5);
        if (object.collision || object.sequence_time >= 240) {
            for (float i = 0; i < 8; ++i) {
                float args[3];
                args[0] = i * 45 + RandomRange(20);
                args[1] = RandomRange(6) + 10.0f;
                args[2] = 15;
                FrogPart(object, id, args);
            }
            --object.lifetime;
            return false;
        }
    }
    ObjectSetup::StartMotion(object);
    Move(object);
    if (object.position.x > kStageWidth + 100 || object.position.x < -100 ||
        object.position.y > 1280 || object.position.y < -250) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline void SplitSnake(Object& object) {
    float args[4];
    args[0] = 0;
    args[1] = 5;
    args[2] = 1;
    args[3] = static_cast<float>(1 - 2 * (Sin(-object.parameters[0]) < 0));
    object.Spawn(816, object.position.x, object.position.y, object.direction, 1, args, 4);
    args[2] = 3;
    object.Spawn(816, object.position.x, object.position.y, object.direction, 1, args, 4);
    args[2] = 4;
    object.Spawn(816, object.position.x, object.position.y, object.direction, 1, args, 4);
    --object.lifetime;
}

__forceinline void TurnSnake(Object& object, float angle) {
    object.parameters[1] = 0;
    object.parameters[0] = angle;
    float args[4];
    args[0] = angle;
    args[1] = 0;
    args[2] = 3;
#ifndef TH123_MATCH_RETAIL_LAYOUT
    // The turn flashes only use the first three entries. Retail copies four.
    args[3] = 0;
#endif
    object.Spawn(816, object.position.x, object.position.y, object.direction, 1, args, 4);
    args[2] = 4;
    object.Spawn(816, object.position.x, object.position.y, object.direction, 1, args, 4);
}

__forceinline int SnakeGraze(const Object& object) {
    int cost = 5;
    if (object.fighter->skill_levels[5] >= 3) {
        cost = 8;
    }
    if (object.fighter->skill_levels[5] >= 4) {
        cost = 10;
    }
    return cost;
}

__forceinline void SnakeTrail(Object& object) {
    object.action_values[0] = Sin(object.sequence_time * 30.0f) * 10;
    if (object.linked_parent->parameters[3] == -1) {
        object.action_values[0] = Sin(-static_cast<float>(object.sequence_time) * 30) * 10;
    }
    object.position.x = object.linked_parent->position.x + object.direction *
        (Cos(object.linked_parent->parameters[0] + 90) * object.action_values[0]);
    object.position.y = object.linked_parent->position.y +
        Sin(object.linked_parent->parameters[0] + 90) * object.action_values[0];
}

__forceinline bool RecastEarth(const Object& object) {
    return (object.fighter->action == 530 || object.fighter->action == 531) &&
           !object.fighter->sequence && !object.fighter->frame;
}

__forceinline void RockSpray(Object& object) {
    float args[3];
    args[0] = -static_cast<float>(RandomRange(60)) - 60;
    args[1] = RandomRange(50) * 0.1f + 10;
    args[2] = (RandomRange(100) > 50) + 5.0f;
    object.Spawn(817, object.position.x + RandomRange(30) - 15, object.position.y,
                 object.direction, 1, args, 3);
}

__forceinline void RockLine(Object& object, float* args, bool minor) {
    for (int i = 0; i < 6; ++i) {
        if (object.parameters[3] != 0) {
            args[0] = -static_cast<float>(RandomRange(20)) - 30;
        } else {
            args[0] = -static_cast<float>(RandomRange(20)) - 60;
        }
        args[1] = RandomRange(minor ? 150 : 100) * 0.1f + (minor ? 10 : 15);
        args[2] = minor ? 7.0f : 2.0f;
        object.Spawn(817, object.position.x + RandomRange(100) - 50, object.position.y,
                     object.direction, 1, args, 3);
    }
}

__forceinline void Erupt(Object& object) {
    float args[3];
    RockLine(object, args, false);
    RockLine(object, args, true);
    for (int i = 0; i < 6; ++i) {
        args[0] = -static_cast<float>(RandomRange(100)) - 40;
        args[1] = RandomRange(4) + 7.0f;
        args[2] = 4;
        object.Spawn(817, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    args[1] = 1.5f;
    args[2] = 3;
    object.Spawn(817, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(38);
    --object.lifetime;
}

__forceinline bool Rock(Object& object, bool minor) {
    if (object.SpawnOnHit(0, 0, minor ? 2 : 4)) {
        --object.lifetime;
        return false;
    }
    object.speed.y -= 0.75f;
    if (object.collision) {
        for (int i = 0; i < (minor ? 2 : 3); ++i) {
            float args[3];
            args[0] = -static_cast<float>(RandomRange(140)) - 20;
            args[1] = RandomRange(10) + 10.0f;
            args[2] = 4;
            object.Spawn(817, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
        --object.lifetime;
        return false;
    }
    if (object.position.y < object.GroundHeight()) {
        float args[3];
        for (int i = 0; i < (minor ? 2 : 3); ++i) {
            args[0] = -static_cast<float>(RandomRange(160)) - 10;
            args[1] = RandomRange(4) + 3.0f;
            args[2] = 4;
            object.Spawn(817, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
        args[1] = minor ? object.scale.x * 0.75f : object.scale.x;
        args[2] = 3;
        object.Spawn(817, object.position.x, object.position.y, object.direction, 1, args, 3);
        --object.lifetime;
        return false;
    }
    object.position.y += object.speed.y;
    object.position.x += object.direction * object.speed.x;
    return true;
}

__forceinline bool ShieldOwner(const Object& object) {
    return object.fighter->action >= 540 && object.fighter->action <= 544;
}

__forceinline void ShieldTime(Object& object, bool ending) {
    if (object.fighter->skill_levels[2] == 0) {
        object.fighter->assist_durations[0] = 480;
    } else {
        object.fighter->assist_durations[0] = (14 - object.fighter->skill_levels[2]) * 30;
    }
    object.fighter->assist_cooldowns[0] = object.fighter->assist_durations[0] + (ending ? 0 : 30);
}

__forceinline void BeamTime(Object& object) {
    object.fighter->assist_durations[0] = (13 - object.fighter->skill_levels[6]) * 30;
    object.fighter->assist_cooldowns[0] = object.fighter->assist_durations[0];
}

__forceinline void BeamWind(Object& object) {
    if (object.fighter->wind_speed != 0 &&
        (Sin(object.fighter->wind_angle) * object.fighter->wind_speed < 0 ||
         Sin(object.fighter->wind_angle) * object.fighter->wind_speed > 0)) {
        object.position.y += Sin(object.fighter->wind_angle) * object.fighter->wind_speed * 0.25f;
    }
}

__forceinline void CancelBeam(Object& object) {
    if (object.SpawnOnHit(0, 0, 0)) {
        object.action_data[0] = 2;
        object.collision_limit = 0;
    }
}

__forceinline bool Beam(Object& object) {
    object.action_values[0] -= 30;
    if (!object.action_data[0]) {
        object.scale.y += 0.03f;
        if (object.sequence_time >= 30) {
            object.collision_limit = 3;
            if (object.fighter->skill_levels[6] >= 2) {
                object.collision_limit = 4;
            }
            if (object.fighter->skill_levels[6] >= 3) {
                object.collision_limit = 5;
            }
            if (object.fighter->skill_levels[6] >= 4) {
                object.collision_limit = 6;
            }
            object.action_data[0] = 1;
            object.sequence_time = 0;
        }
        CancelBeam(object);
    }
    if (object.action_data[0] == 1) {
        object.SetExtraBox(0, static_cast<int>(50 * object.scale.y), 1280,
                           static_cast<int>(-50 * object.scale.y), 0, 0, 0);
        object.scale.y += (2 - object.scale.y) * 0.3f;
        object.CheckGraze(0);
        if (object.collision && ++object.action_data[1] >= 12) {
            object.action_data[1] = 0;
            object.collision = AttackObject::kNoContact;
        }
        CancelBeam(object);
        if (object.collision_limit <= 0 || object.sequence_time >= 70) {
            object.action_data[0] = 2;
        }
        if (object.sequence_time % 2 == 0) {
            float args[] = {0, 0, 2};
            object.Spawn(821, object.position.x + RandomRange(1280), 20.0f - RandomRange(40),
                         object.direction, 1, args, 3);
        }
    }
    if (object.action_data[0] == 2) {
        object.scale.y *= 0.98f;
        if (!Fade(object, 10)) {
            return false;
        }
    }
    BeamWind(object);
    return true;
}

__forceinline bool DropOwner(const Object& object) {
    return object.fighter->action >= 550 && object.fighter->action <= 554;
}

__forceinline void DropTime(Object& object) {
    object.fighter->assist_durations[0] = (11 - object.fighter->skill_levels[10]) * 30;
    object.fighter->assist_cooldowns[0] = object.fighter->assist_durations[0];
}

__forceinline void DropImpact(Object& object) {
    object.fighter->PlayCharacterSound(44);
    object.speed.x = 0;
    object.speed.y = 0;
    object.gravity.y = 0;
    object.position.y = object.GroundHeight() - object.parameters[1];
    object.collision_limit = 0;
    object.fighter->ShakeCamera(5);
    object.action_data[0] = 1;
    for (float i = 0; i < 8; ++i) {
        float args[3];
        args[0] = i * 45 + RandomRange(20);
        args[1] = RandomRange(30) * 0.1f + 15;
        args[2] = 5;
        object.Spawn(822, object.position.x, object.position.y, object.direction,
                     1 - 2 * (Sin(-args[0]) >= 0), args, 3);
    }
    object.sequence_time = 0;
}

__forceinline void BubbleTime(Object& object) {
    if (!object.fighter->skill_levels[3]) {
        object.fighter->assist_durations[1] = 330;
    } else {
        object.fighter->assist_durations[1] = 290 - object.fighter->skill_levels[3] * 20;
    }
    object.fighter->assist_cooldowns[1] = object.fighter->assist_durations[1];
}

__forceinline void HalfWind(Object& object, bool grounded) {
    if (object.fighter->wind_speed != 0) {
        if (Sin(object.fighter->wind_angle) * object.fighter->wind_speed < 0 ||
            Sin(object.fighter->wind_angle) * object.fighter->wind_speed > 0) {
            object.position.y +=
                Sin(object.fighter->wind_angle) * object.fighter->wind_speed * 0.5f;
            if (grounded && object.position.y <= object.GroundHeight()) {
                object.position.y = object.GroundHeight();
            }
        }
        object.position.x += object.fighter->wind_direction *
                             (Cos(object.fighter->wind_angle) * object.fighter->wind_speed) * 0.5f;
    }
}

__forceinline void EndBubble(Object& object) {
    object.SetSequence(2);
    object.scale.x = 1;
    object.scale.y = 1;
}

__forceinline void BubbleFragments(Object& object, float* args, int count,
                                   unsigned int range, float speed) {
    for (int i = 0; i < count; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(range) + speed;
        args[2] = 6;
        object.Spawn(825, object.position.x + object.direction * (args[1] * 10 * Cos(-args[0])),
                     object.position.y + args[1] * 10 * Sin(-args[0]),
                     object.direction, 1, args, 3);
    }
}

__forceinline void BurstBubble(Object& object, float* args, float speed) {
    object.fighter->PlayCharacterSound(52);
    BubbleFragments(object, args, 15, 7, speed);
    if (object.position.y - object.GroundHeight() <= 200) {
        for (float i = 0; i < 10; ++i) {
            args[0] = i * 36 + RandomRange(15);
            args[1] = RandomRange(30) * 0.1f + 20;
            args[2] = 2;
            object.Spawn(848, object.position.x, object.GroundHeight(), object.direction,
                         1 - 2 * (Sin(-args[0]) >= 0), args, 3);
        }
    }
}

__forceinline bool Bubble(Object& object) {
    if (object.frame) {
        --object.lifetime;
        return false;
    }
    object.action_values[0] += 0.05f;
    if (object.action_values[0] > 1) {
        object.action_values[0] = 1;
    }
    object.scale.x = (Sin(object.sequence_time * 3.0f) * 0.1f + 1) * object.action_values[0];
    object.scale.y = (Sin(object.sequence_time * 3.0f + 90) * 0.1f + 1) * object.action_values[0];
    if (object.channels.alpha <= 235) {
        object.channels.alpha += 20;
    } else {
        object.channels.alpha = 255;
    }
    if (object.linked_parent) {
        object.position.x = object.linked_parent->position.x;
        object.position.y = object.linked_parent->position.y + 100;
        if (object.linked_parent->sequence >= 2) {
            float args[3];
            BurstBubble(object, args, 8);
            object.NextFrame();
            return false;
        }
        if (object.hp <= -object.parameters[1]) {
            float args[3];
            BurstBubble(object, args, 3);
            object.linked_parent->action_data[0] = 1;
            object.NextFrame();
            return false;
        }
    } else {
        float args[3];
        BurstBubble(object, args, 3);
        object.NextFrame();
        return false;
    }
    return true;
}

__forceinline void CreateBubble(Object& object) {
    float args[3];
    args[0] = 0;
    args[1] = object.fighter->skill_levels[3] * 750.0f + 1500;
    args[2] = 3;
    if (object.fighter->skill_levels[3] >= 1) {
        args[2] = 4;
    }
    if (object.fighter->skill_levels[3] >= 3) {
        args[2] = 5;
    }
    object.SpawnChild(825, object.position.x, object.position.y + 100,
                      object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(51);
}

__forceinline bool BubbleRing(Object& object) {
    if (object.linked_parent) {
        object.linked_parent->action_data[0] = 1;
    }
    float args[3];
    BurstBubble(object, args, 3);
    if (object.fighter->skill_levels[3] >= 3) {
        for (float i = 0; i < 8; ++i) {
            const float angle = 22.5f - i * 45;
            args[0] = Cos(angle) * 3;
            args[1] = Sin(angle) * 3;
            args[2] = 8;
            object.Spawn(825, object.position.x + object.direction * (Cos(angle) * 75),
                         object.position.y + Sin(angle) * 75, object.direction, 1, args, 3);
        }
        --object.lifetime;
        return false;
    }
    if (object.fighter->skill_levels[3] >= 1) {
        for (float i = 0; i < 6; ++i) {
            const float angle = -i * 60;
            args[0] = Cos(angle) * 2;
            args[1] = Sin(angle) * 2 + 5;
            args[2] = 8;
            object.Spawn(825, object.position.x + object.direction * (Cos(angle) * 60),
                         object.position.y + Sin(angle) * 60, object.direction, 1, args, 3);
        }
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline void AssistTime(Object& object) {
    object.fighter->assist_durations[1] = (16 - object.fighter->skill_levels[7]) * 20;
    object.fighter->assist_cooldowns[1] = object.fighter->assist_durations[1] + 30;
}

__forceinline void WithdrawAssist(Object& object) {
    object.collision_limit = 0;
    object.scale.x *= 0.9f;
    object.scale.y += object.action_values[0];
    object.action_values[0] += 0.05f;
    object.fighter->assist_cooldowns[1] = 180;
    object.fighter->assist_durations[1] = 180;
    Fade(object, 10);
}

__forceinline void BurrowTime(Object& object, bool ending = false) {
    object.fighter->assist_durations[1] = (13 - object.fighter->skill_levels[11]) * 30;
    object.fighter->assist_cooldowns[1] = object.fighter->assist_durations[1] + (ending ? 0 : 30);
}

__forceinline void StopBurrow(Object& object) {
    object.action_data[0] = 1;
    HoldPillar(object);
    object.speed.y = 0;
    object.speed.x = 0;
}

__forceinline bool CanEmerge(const Object& object) {
    return object.opponent->action != 98 && object.opponent->action != 99 &&
           object.opponent->action != 197 && object.opponent->action != 198 &&
           object.opponent->action != 199;
}

__forceinline void Emerge(Object& object) {
    object.fighter->PlayCharacterSound(55);
    object.NextSequence();
    float args[3];
    if (object.fighter->skill_levels[11] >= 3) {
        object.SetSequence(10);
        for (float i = 0; i < 10; ++i) {
            args[0] = i * 36 + RandomRange(20);
            args[1] = RandomRange(50) + 75.0f;
            args[2] = 11;
            object.SpawnChild(827, object.position.x, object.position.y, object.direction,
                              1 - 2 * (Sin(-args[0]) > 0), args, 3);
        }
    }
    object.speed.y = object.parameters[1];
    object.fighter->ShakeCamera(6);
    for (float i = 0; i < 10; ++i) {
        args[0] = i * 36 + RandomRange(20);
        args[1] = RandomRange(5) + 10.0f;
        args[2] = 7;
        object.Spawn(827, object.position.x, object.GroundHeight(), object.direction,
                     1 - 2 * (Sin(args[0]) > 0), args, 3);
    }
    for (int i = 0; i < 7; ++i) {
        args[0] = -40.0f - RandomRange(100);
        args[1] = RandomRange(5) + 15.0f;
        args[2] = (RandomRange(100) >= 50) + 8.0f;
        object.Spawn(827, object.position.x + object.direction * (Cos(-args[0]) * 100),
                     object.GroundHeight(), object.direction, 1, args, 3);
    }
}

} // namespace sanae_objects
