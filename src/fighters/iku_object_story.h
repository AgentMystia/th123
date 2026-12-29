#pragma once

#include "fighters/iku_object_motion.h"

namespace iku_objects {

__forceinline void ExtendPair(Object& object) {
    object.rotation.z += object.parameters[0];
    switch (g_Difficulty) {
    case 3:
        object.scale.x += 0.05f;
        if (object.scale.x >= 7) {
            object.scale.x = 7;
        }
        break;
    case 2:
        object.scale.x += 0.06f;
        if (object.scale.x >= 6) {
            object.scale.x = 6;
        }
        break;
    case 1:
        object.scale.x += 0.04f;
        if (object.scale.x >= 4) {
            object.scale.x = 4;
        }
        break;
    case 0:
        object.scale.x += 0.025f;
        if (object.scale.x >= 2.5f) {
            object.scale.x = 2.5f;
        }
        break;
    }
    object.CheckGraze(0);
    object.CheckCancel(0);
    if (object.action_data[0] == 1 || object.fighter->hp <= 0) {
        object.collision_limit = 0;
    }
    object.SetExtraBox(static_cast<int>(-50 * object.scale.x), 10,
                       static_cast<int>(50 * object.scale.x), -10,
                       static_cast<short>(object.rotation.z), 0, 0);
    if (object.collision && object.collision_limit > 0 && ++object.action_data[1] >= 10) {
        object.action_data[1] = 0;
        object.collision = AttackObject::kNoContact;
    }
}

// Each new pair carries an angular increment and a separate travel angle.
__forceinline void LaunchPair(Object& object) {
    float args[3];
    args[0] = ObjectSetup::RandomStep(10, 0.1f) + 1;
    if (RandomRange(100) <= 50) {
        args[0] *= -1;
    }
    args[1] = -Atan2(object.opponent->position.y + 100 - object.position.y,
                     (object.opponent->position.x - object.position.x) * object.direction);
    args[2] = 2;
    object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[0] = 0;
    args[1] = 0;
    args[2] = 6;
    object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void EndStrike(Object& object) {
    --object.lifetime;
    float args[3] = {0, 0, 5};
    object.Spawn(910, object.position.x, 0, object.direction, 1, args, 3);
    args[2] = 1;
    object.Spawn(910, object.position.x, 0, object.direction, 1, args, 3);
    args[2] = 2;
    object.Spawn(910, object.position.x, 0, object.direction, -1, args, 3);
    for (int angle = 0; angle < 360; angle += 45) {
        args[0] = angle + 22.5f + object.action_values[0];
        args[1] = 30;
        args[2] = 3;
        if (args[0] >= 0 && args[0] <= 180) {
            object.Spawn(910, object.position.x, object.position.y, object.direction, 1, args, 3);
        } else {
            object.Spawn(910, object.position.x, object.position.y, object.direction, -1, args, 3);
        }
    }
    if (g_Difficulty == 3) {
        for (int i = 0; i < 7; ++i) {
            args[0] = -10.0f - RandomRange(160);
            args[1] = RandomRange(25) + 10.0f;
            args[2] = 7;
            object.Spawn(910, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
    }
    object.fighter->PlayCharacterSound(13);
}

// The second parameter selects tracking, a local spread, or a full-stage spread.
// Each pattern tests its count only at the next strike interval.
__forceinline bool StrikePattern(Object& object) {
    if (object.fighter->hp <= 0) {
        --object.lifetime;
        return false;
    }
    if (object.parameters[1] == 0) {
        int count;
        int interval;
        switch (g_Difficulty) {
        case 3: count = 5; interval = 30; break;
        case 2: count = 4; interval = 30; break;
        case 1: count = 3; interval = 30; break;
        case 0: count = 2; interval = 45; break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
        default: return true;
#endif
        }
        if (object.sequence_time % interval == 0) {
            if (object.action_data[0] >= count) {
                --object.lifetime;
                return false;
            }
            ++object.action_data[0];
            float args[3] = {0, 45, 4};
            object.Spawn(910, object.opponent->position.x, object.opponent->GroundHeight(),
                         1 - 2 * (RandomRange(100) > 50), 1, args, 3);
        }
    }
    if (object.parameters[1] == 1) {
        int count;
        int interval;
        switch (g_Difficulty) {
        case 3: count = 10; interval = 13; break;
        case 2: count = 8; interval = 15; break;
        case 1: count = 6; interval = 20; break;
        case 0: count = 4; interval = 25; break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
        default: return true;
#endif
        }
        if (object.sequence_time % interval == 0) {
            if (object.action_data[0] >= count) {
                --object.lifetime;
                return false;
            }
            ++object.action_data[0];
            float args[3] = {0, 15, 4};
            object.Spawn(910, object.position.x + RandomRange(600) - 300, object.GroundHeight(),
                         1 - 2 * (RandomRange(100) > 50), 1, args, 3);
        }
    }
    if (object.parameters[1] == 2) {
        int count;
        int interval;
        switch (g_Difficulty) {
        case 3: count = 8; interval = 40; break;
        case 2: count = 6; interval = 40; break;
        case 1: count = 4; interval = 40; break;
        case 0: count = 3; interval = 40; break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
        default: return true;
#endif
        }
        if (object.sequence_time % interval == 0) {
            if (object.action_data[0] >= count) {
                --object.lifetime;
                return false;
            }
            ++object.action_data[0];
            float args[3] = {0, 45, 4};
            object.Spawn(910, static_cast<float>(RandomRange(1280)), 0,
                         1 - 2 * (RandomRange(100) > 50), 1, args, 3);
        }
    }
    return true;
}

__forceinline void VeilSpark(Object& object, short action) {
    if (object.sequence_time % 4 == 0) {
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.scale.y = object.scale.x = ObjectSetup::RandomStep(75, 0.01f) + 0.75f;
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(15) + 10.0f;
        args[2] = 4;
        object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

// Recover from contact without resetting the timer in action_data[2].
__forceinline void RestartVeil(Object& object) {
    object.fighter->PlayCharacterSound(0);
    object.action_data[3] = 0;
    object.action_data[0] = 0;
    object.action_data[1] = 0;
    object.collision_limit = 1;
    object.collision = AttackObject::kNoContact;
    float args[3] = {0, 0, 6};
    object.SpawnChild(859, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 5;
    object.SpawnChild(859, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 9;
    object.SpawnChild(859, object.position.x, object.position.y, object.direction, -1, args, 3);
}

__forceinline void VeilShadow(Object& object) {
    object.position.x = object.linked_parent->position.x;
    object.position.y = object.GroundHeight();
    if (object.linked_parent->position.y >= 150) {
        object.scale.y = object.scale.x = 1;
        if (object.linked_parent->position.y <= 405) {
            object.channels.alpha = static_cast<unsigned char>(405 - object.linked_parent->position.y);
        } else {
            object.channels.alpha = 0;
        }
    } else {
        object.scale.y = object.scale.x = (150 - object.linked_parent->position.y) / 150 + 1;
        object.channels.alpha = 255;
    }
}

__forceinline bool VeilFragment(Object& object) {
    ObjectSetup::StartMotion(object);
    object.parameters[1] *= 0.98f;
    if (Outside(object)) {
        --object.lifetime;
        return false;
    }
    if (object.sequence_time >= 10 && !DimLightning(object, 10)) {
        return false;
    }
    Move(object);
    return true;
}

__forceinline bool VeilPulse(Object& object) {
    if (!object.linked_parent || object.linked_parent->action_data[0]) {
        --object.lifetime;
        return false;
    }
    object.position.x = object.linked_parent->position.x;
    object.position.y = object.linked_parent->position.y;
    if (!object.frame_time && object.frame == 4) {
        object.rotation.z = static_cast<float>(RandomRange(360));
    }
    return true;
}

__forceinline bool VeilShot(Object& object) {
    ObjectSetup::StartMotion(object);
    if (Outside(object)) {
        --object.lifetime;
        return false;
    }
    if (object.collision || object.position.y <= 0 || object.action_data[0] == 1) {
        object.rotation.z = static_cast<float>(RandomRange(360));
        object.NextSequence();
        object.speed.x = 0;
        object.speed.y = 0;
        return false;
    }
    Move(object);
    return true;
}

} // namespace iku_objects
