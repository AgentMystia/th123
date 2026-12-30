#pragma once

#include "fighters/yukari_object_skills.h"
#include "fighters/yukari_object_spells.h"

#include <cassert>

namespace yukari_objects {

__forceinline bool GateRing(Object& object) {
    object.rotation.z += object.action_values[0];
    object.action_values[0] *= 0.95f;
    object.scale.y = object.scale.x += object.parameters[1];
    object.parameters[1] *= 0.95f;
    return Fade(object, 5);
}

__forceinline void Orbit(Object& object) {
    object.position.x = object.action_values[0] + Cos(-object.parameters[0]) * object.parameters[1];
    object.position.y = object.action_values[1] + Sin(-object.parameters[0]) * object.parameters[1];
}

__forceinline void OrbitStep(Object& object, float* const& args, float* values, bool pulse) {
    object.CheckGraze(0);
    object.CheckCancel(0);
    if (pulse) {
        object.parameters[0] += object.direction * 2;
        args[1] += values[2];
        object.action_values[2] -= 0.2f;
        if (object.action_values[2] < 0) {
            object.action_values[2] = 0;
        }
        if (object.action_values[2] == 0 && ++object.action_data[3] >= 40) {
            object.action_data[3] = 0;
            object.action_values[2] = 10;
        }
    } else {
        args[1] += values[2];
        object.parameters[0] += object.direction * 2;
    }
    if (object.collision && ++object.action_data[1] >= 15) {
        object.action_data[1] = 0;
        object.collision = AttackObject::kNoContact;
        object.collision_limit = 1;
    }
    if (object.fighter->hp <= 0 || object.parameters[1] >= kStageWidth) {
        object.action_data[0] = 1;
        object.collision_limit = 0;
        object.scale.y = object.scale.x = 4;
    }
}

__forceinline void CopyOwner(Object& object) {
    object.position.x = object.fighter->position.x;
    object.position.y = object.fighter->position.y;
}

__forceinline void LiftSpark(Object& object, float* args, int range, float offset) {
    args[0] = -50.0f - RandomRange(50);
    args[1] = RandomRange(range) * 0.1f + offset;
    args[2] = 12;
    object.Spawn(910, object.position.x + object.direction * 150, object.fighter->position.y,
                 object.direction, 1, args, 3);
}

__forceinline void LiftVolley(Object& object) {
    float args[3];
    switch (g_Difficulty) {
    case 3:
        if (object.sequence_time % 2 == 0) {
            LiftSpark(object, args, 100, 10);
        }
        break;
    case 2:
        if (object.sequence_time % 4 == 0) {
            LiftSpark(object, args, 80, 8);
        }
        break;
    case 1:
        if (object.sequence_time % 6 == 0) {
            LiftSpark(object, args, 50, 5);
        }
        break;
    }
}

__forceinline bool LiftSparkOutside(const Object& object) {
    return object.position.x < -50 || object.position.x > kStageWidth + 50;
}

__forceinline void StoryGate(Object& object) {
    if (object.opponent->position.x - object.position.x > 0) {
        object.direction = 1;
    } else {
        object.direction = -1;
    }
    if (object.sequence_time == 60) {
        float args[] = {0, RandomRange(10) + 30.0f, 1};
        object.Spawn(920, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[2] = 2;
        object.Spawn(920, object.position.x, object.position.y, object.direction, 1, args, 3);
        object.fighter->PlayCharacterSound(2);
    }
    object.scale.y = object.scale.x *= 0.95f;
}

__forceinline void StoryBeamLine(Object& object) {
    float args[] = {static_cast<float>(RandomRange(360)), 80.0f - object.sequence_time, 1};
    object.Spawn(930, object.position.x + Cos(180 - args[0]) * 1280 * object.direction,
                 object.position.y + Sin(180 - args[0]) * 1280, object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(22);
}

__forceinline bool StoryBeam(Object& object) {
    object.rotation.z += 3;
    if (object.sequence_time >= 80) {
        object.scale.y = object.scale.x += 0.2f;
        return FadeToBlue(object, 25);
    }
    if (object.sequence_time % 6 == 0) {
        float args[] = {object.rotation.z, object.scale.x, 3};
        object.Spawn(930, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    switch (g_Difficulty) {
    case 3:
        if (object.sequence_time == 40 || object.sequence_time == 45 || object.sequence_time == 50) {
            StoryBeamLine(object);
        }
        break;
    case 2:
        if (object.sequence_time == 40 || object.sequence_time == 45 || object.sequence_time == 50) {
            StoryBeamLine(object);
        }
        break;
    case 1:
        if (object.sequence_time == 45 || object.sequence_time == 50) {
            StoryBeamLine(object);
        }
        break;
    case 0:
        if (object.sequence_time == 50) {
            StoryBeamLine(object);
        }
        break;
    }
    object.scale.y = object.scale.x = 1 - object.action_values[0];
    object.action_values[0] *= 0.9f;
    if (object.fighter->hp <= 0) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline bool ExtraBeams(Object& object) {
    object.rotation.z += 3;
    if (object.sequence_time >= 80) {
        object.scale.y = object.scale.x += 0.2f;
        return FadeToBlue(object, 25);
    }
    if (object.SpawnOnHit(0, 2, 5)) {
        --object.lifetime;
        return false;
    }
    if (object.sequence_time % 6 == 0) {
        float args[] = {object.rotation.z, object.scale.x, 3};
        object.Spawn(812, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence_time == 40 || object.sequence_time == 45 || object.sequence_time == 50 ||
        object.sequence_time == 55 || object.sequence_time == 60) {
        BeamLine(object);
    }
    object.scale.y = object.scale.x = 1 - object.action_values[0];
    object.action_values[0] *= 0.9f;
    if (object.SpawnOnHit(0, 2, 5)) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline bool MoveLine(Object& object) {
    Move(object);
    if (object.position.x > kStageWidth + 200 || object.position.x < -200 ||
        object.position.y > 1100 || object.position.y < -150) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline void LineShot(Object& object, float distance, float* args) {
    object.Spawn(940, object.position.x + Cos(-object.rotation.z) * distance,
                 object.position.y + Sin(-object.rotation.z) * distance, object.direction, 1, args, 3);
}

__forceinline void LineVolley(Object& object) {
    assert(g_Difficulty >= 0 && g_Difficulty <= 3);
    int interval;
#ifndef TH123_MATCH_RETAIL_LAYOUT
    interval = 20;
#endif
    switch (g_Difficulty) {
    case 3:
        interval = 6;
        break;
    case 2:
        interval = 8;
        break;
    case 1:
        interval = 10;
        break;
    case 0:
        interval = 20;
        break;
    }
    if (object.sequence_time % interval == 0) {
        float distance = (object.sequence_time - 20) * 10.0f;
        if (distance <= kStageWidth + 200) {
            object.fighter->PlayCharacterSound(2);
            float args[] = {object.rotation.z + 90 + object.parameters[1] * 0.5f, 3, 3};
            LineShot(object, distance, args);
            args[0] = object.rotation.z - 90 - object.parameters[1] * 0.5f;
            LineShot(object, distance, args);
            args[0] = 0;
            args[1] = 0;
            args[2] = 4;
            LineShot(object, distance, args);
        }
    }
    if (object.sequence_time >= 90) {
        object.action_data[0] = 1;
    }
}

__forceinline bool EndHitEffect(const Object& object) {
    return object.fighter->action <= 49 || (object.fighter->action >= 200 && object.fighter->action <= 700);
}

__forceinline bool Wakeup(const Object& object) {
    return object.fighter->action == 199 || object.fighter->action == 198 || object.fighter->action == 197;
}

__forceinline void FollowGuard(Object& object, int x, int y) {
    object.position.x = object.fighter->position.x + object.direction * x;
    object.position.y = object.fighter->position.y + y;
}

} // namespace yukari_objects
