#pragma once

#include "fighters/marisa_object_spells.h"

extern "C" __declspec(noinline) float __cdecl sqrtf(float);

namespace marisa_objects {

__forceinline void StoryStarFlash(Object& object) {
    float args[] = {0, 0, 12};
    object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline bool StoryStar(Object& object) {
    if (object.fighter->IsHit()) {
        --object.lifetime;
        return false;
    }
    object.CheckGraze(20);
    object.rotation.z += object.action_values[2];
    if (!object.action_data[0]) {
        if (object.fighter->action == 710) {
            if (object.fighter->sequence <= 2) {
                object.parameters[0] += object.parameters[3];
                object.parameters[1] += 1;
                object.position.x = object.fighter->position.x + object.direction *
                    (object.fighter->attack_frame->effect_x +
                     object.parameters[1] * Cos(-object.parameters[0]));
                object.position.y = object.fighter->position.y - object.fighter->attack_frame->effect_y +
                                    Sin(-object.parameters[0]) * object.parameters[1];
            }
            if (object.fighter->sequence == 3) {
                object.collision_limit = 1;
                object.collision = AttackObject::kNoContact;
                object.action_data[0] = 1;
                object.parameters[1] *= Tan(object.parameters[3]);
                object.parameters[0] += 90;
            }
        }
        if (object.collision == AttackObject::kGrazed) {
            StoryStarFlash(object);
            --object.lifetime;
            return false;
        }
    } else {
        if (object.collision) {
            StoryStarFlash(object);
            --object.lifetime;
            return false;
        }
        StartMotion(object);
        if (object.sequence_time % 20 == 0) {
            float args[] = {object.parameters[0] + 150 + RandomRange(60),
                            RandomRange(9) + 6.0f, object.sequence + 14.0f};
            object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
        Move(object);
        if (OutsideHigh(object)) {
            --object.lifetime;
            return false;
        }
    }
    return true;
}

__forceinline void StoryStarChild(Object& object, float sequence) {
    float args[] = {0, 0, sequence};
    object.SpawnChild(900, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void ArcImpact(Object& object) {
    float args[] = {0, 0.5f, 3};
    object.Spawn(910, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 9;
    object.Spawn(910, object.position.x, object.position.y, object.direction, 1, args, 3);
    for (int i = 0; i < 5; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(10) + 10.0f;
        args[2] = 1;
        object.Spawn(910, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void ArcLanding(Object& object) {
    object.fighter->PlayCharacterSound(13);
    float args[3];
    args[0] = 0;
    args[1] = 0;
    args[2] = 5;
    switch (g_Difficulty) {
    case 3:
        args[2] = 7;
        break;
    case 2:
        args[2] = 6;
        break;
    case 1:
        args[2] = 5;
        break;
    case 0:
        args[2] = 5;
        break;
    }
    object.ShakeCamera(10);
    object.Spawn(910, object.position.x, object.GroundHeight(), object.direction, 1, args, 3);
    args[1] = 0.5f;
    args[2] = 4;
    object.Spawn(910, object.position.x, object.GroundHeight(), object.direction, 1, args, 3);
    for (int i = 0; i < 7; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(10) + 15.0f;
        args[2] = 2;
        object.Spawn(910, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void BounceArc(Object& object) {
    if (object.direction * object.speed.x > 0 && object.position.x > kStageWidth) {
        object.speed.x = -object.speed.x;
        ++object.action_data[0];
    }
    if (object.direction * object.speed.x < 0 && object.position.x < 0) {
        object.speed.x = -object.speed.x;
        ++object.action_data[0];
    }
    if (object.speed.y > 0 && object.position.y > 900) {
        object.speed.y = -object.speed.y;
        ++object.action_data[0];
    }
}

__forceinline bool Arc(Object& object) {
    if (object.fighter->IsHit()) {
        --object.lifetime;
        return false;
    }
    object.CheckGraze(20);
    if (object.collision) {
        ArcImpact(object);
        --object.lifetime;
        return false;
    }
    if (object.sequence_time % 5 == 0) {
        float args[] = {150 - Atan2(object.speed.y, object.speed.x) + RandomRange(60),
                        RandomRange(12) + 8.0f, 1};
        object.Spawn(910, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    // Only difficulties 0 through 3 initialize the bounce counts in retail.
    int limit;
    int minimum;
    switch (g_Difficulty) {
    case 3:
        limit = 4;
        minimum = 1;
        break;
    case 2:
        limit = 3;
        minimum = 1;
        break;
    case 1:
        limit = 2;
        minimum = 1;
        break;
    case 0:
        limit = 1;
        minimum = 0;
        break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
    default:
        --object.lifetime;
        return false;
#endif
    }
    if (object.action_data[0] < limit) {
        BounceArc(object);
    }
    if (object.speed.y < 0 && object.position.y < object.GroundHeight()) {
        if (object.action_data[0] >= minimum) {
            ArcLanding(object);
            --object.lifetime;
            return false;
        }
        if (object.action_data[0] < limit) {
            object.speed.y = -object.speed.y;
            ++object.action_data[0];
        }
    }
    object.rotation.z = -Atan2(object.speed.y, object.speed.x);
    if (object.position.x > kStageWidth + 300 || object.position.x < -300 ||
        object.position.y > 1300 || object.position.y < -500) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline bool ArcParticle(Object& object, bool flat) {
    StartMotion(object);
    Damp(object, 0.95f, 1);
    object.action_values[0] += 0.05f;
    if (flat) {
        object.speed.y *= 0.2f;
    }
    object.speed.y += object.action_values[0];
    object.rotation.z += object.action_values[1];
    Grow(object, 0.01f);
    if (object.channels.alpha < 8) {
        --object.lifetime;
        return false;
    }
    object.channels.alpha -= 8;
    object.channels.red -= 8;
    object.channels.green -= 8;
    return true;
}

__forceinline bool ArcFlash(Object& object) {
    object.scale.y = object.scale.x *= 0.95f;
    if (!DrainAlpha(object, 10)) {
        return false;
    }
    object.channels.red -= 10;
    object.channels.green -= 10;
    return true;
}

__forceinline void AtEffectPoint(Object& object) {
    object.position.x = object.fighter->position.x +
                        object.fighter->direction * object.fighter->attack_frame->effect_x;
    object.position.y = object.fighter->position.y - object.fighter->attack_frame->effect_y;
}

__forceinline void StoryBeamCollision(Object& object) {
    object.parameters[1] += 3;
    BeamBox(object, 0, object.parameters[0]);
    object.CheckGraze(0);
    if (object.collision && ++object.action_data[1] >= 3) {
        object.collision = AttackObject::kNoContact;
        object.action_data[1] = 0;
    }
    object.CheckCancel(0);
    object.CheckGraze(0);
}

// Both beams use the same difficulty intervals with different particle lifetimes.
__forceinline bool SparkInterval(bool air, int& interval, float& duration) {
    switch (g_Difficulty) {
    case 3:
        interval = 2;
        duration = air ? 300.0f : 120.0f;
        break;
    case 2:
        interval = 3;
        duration = air ? 240.0f : 60.0f;
        break;
    case 1:
        interval = 6;
        duration = air ? 180.0f : 30.0f;
        break;
    case 0:
        interval = 0;
        duration = 0;
        break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
    default:
        return false;
#endif
    }
    return true;
}

__forceinline bool ShrinkBeam(Object& object) {
    object.parameters[1] *= 0.8f;
    object.collision_limit = 0;
    object.scale.y *= 0.85f;
    if (object.scale.y <= 0.01f) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline bool StoryBeam(Object& object) {
    object.action_values[0] -= 20;
    object.action_values[1] += object.parameters[1];
    if (object.action_values[1] > kStageWidth + 100) {
        object.action_values[1] = kStageWidth + 100;
    }
    if (!object.action_data[0]) {
        StoryBeamCollision(object);
        int interval;
        float duration;
        if (!SparkInterval(false, interval, duration)) {
            --object.lifetime;
            return false;
        }
        if (interval && object.sequence_time % interval == 0) {
            float args[] = {RandomRange(40) - 20.0f, RandomRange(9) + 6.0f, 2, duration};
            object.Spawn(920, object.position.x + object.direction *
                              static_cast<float>(RandomRange(
                                  static_cast<unsigned int>(object.action_values[1]))),
                         object.position.y + 10 - RandomRange(20), object.direction, 1, args, 4);
        }
        if (object.fighter->action < 730 || object.fighter->action > 732) {
            --object.lifetime;
            return false;
        }
        if (object.fighter->action == 730 || object.fighter->action == 731) {
            if (object.fighter->sequence >= 4) {
                object.action_data[0] = 1;
            } else {
                AtEffectPoint(object);
            }
        }
        if (object.fighter->IsHit()) {
            --object.lifetime;
            return false;
        }
    } else if (!ShrinkBeam(object)) {
        return false;
    }
    return true;
}

__forceinline void BeamSparks(Object& object, int interval, float duration) {
    if (object.position.x + Cos(-object.parameters[0]) * object.action_values[1] * object.direction <
            kStageWidth + 100 &&
        object.position.x + Cos(-object.parameters[0]) * object.action_values[1] * object.direction > -100 &&
        object.position.y + Sin(-object.parameters[0]) * object.action_values[1] <= 20) {
        if (interval && object.sequence_time % interval == 0) {
            float args[] = {-static_cast<float>(RandomRange(80)) - 40, RandomRange(22) + 3.0f, 2, duration};
            object.Spawn(920, object.position.x + Cos(-object.parameters[0]) *
                              object.action_values[1] * object.direction,
                         object.position.y + Sin(-object.parameters[0]) * object.action_values[1],
                         object.direction, 1, args, 4);
        }
        if (object.sequence_time % 3 == 0) {
            float args[] = {0, 0, 6};
            object.Spawn(920, object.position.x + Cos(-object.parameters[0]) *
                              object.action_values[1] * object.direction,
                         object.position.y + Sin(-object.parameters[0]) * object.action_values[1],
                         object.direction, -1, args, 3);
        }
    }
}

__forceinline bool AirBeam(Object& object) {
    object.action_values[0] -= 20;
    object.action_values[1] += object.parameters[1];
    if (!object.action_data[0]) {
        object.rotation.z = object.parameters[0] = object.fighter->rotation.z;
        object.rotation.z = object.parameters[0];
        float horizontal = Tan(90 - object.parameters[0]) * object.position.y;
        object.action_values[2] = sqrtf(horizontal * horizontal + object.position.y * object.position.y);
        if (object.action_values[1] > object.action_values[2]) {
            object.action_values[1] = object.action_values[2];
        }
        StoryBeamCollision(object);
        if (object.sequence_time % 2 == 0) {
            float args[] = {RandomRange(120) - 60.0f + object.parameters[0], RandomRange(5) + 10.0f, 1};
            object.Spawn(920, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
        int interval;
        float duration;
        if (!SparkInterval(true, interval, duration)) {
            --object.lifetime;
            return false;
        }
        BeamSparks(object, interval, duration);
        if (object.fighter->action != 733) {
            --object.lifetime;
            return false;
        }
        if (object.fighter->sequence >= 6) {
            object.action_data[0] = 1;
        } else {
            object.position.x = object.fighter->position.x + object.fighter->direction *
                (object.fighter->attack_frame->effect_x + Cos(-object.parameters[0]) * 200);
            object.position.y = object.fighter->position.y - object.fighter->attack_frame->effect_y +
                                Sin(-object.parameters[0]) * 200;
        }
        if (object.fighter->IsHit()) {
            --object.lifetime;
            return false;
        }
    } else if (!ShrinkBeam(object)) {
        return false;
    }
    return true;
}

__forceinline void Gather(Object& object) {
    object.position.x = object.action_values[1] +
                        Cos(-object.parameters[0]) * object.parameters[1] * object.direction;
    object.position.y = object.action_values[2] + Sin(-object.parameters[0]) * object.parameters[1];
}

__forceinline bool HasFlare(const Object& object) {
    const Marisa* fighter = object.fighter;
    return (fighter->action == 600 && fighter->sequence == 1) ||
           (fighter->action == 601 && fighter->sequence == 1) ||
           (fighter->action == 602 && fighter->sequence == 1) ||
           (fighter->action == 619 && fighter->sequence == 4) ||
           (fighter->action == 619 && fighter->sequence == 5) ||
           (fighter->action == 731 && fighter->sequence == 1) ||
           (fighter->action == 731 && fighter->sequence == 2) ||
           (fighter->action == 733 && fighter->sequence == 1) ||
           (fighter->action == 733 && fighter->sequence == 2);
}

} // namespace marisa_objects
