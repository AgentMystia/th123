#pragma once

#include "fighters/suwako_object_spells.h"

namespace suwako_objects {

__forceinline void WaveBurst(Object& object, bool high, bool debris) {
    object.fighter->ShakeCamera(10);
    object.fighter->PlayCharacterSound(107);
    float args[3];
    for (float i = 0; i < 12; ++i) {
        args[0] = i * 30 + RandomRange(15);
        args[1] = RandomRange(high ? 50 : 30) * 0.1f + (high ? 20 : 15);
        args[2] = 7;
        object.Spawn(900, object.position.x, object.position.y, object.direction, 1 - 2 * (Sin(-args[0]) > 0),
                     args, 3);
    }
    for (float i = 0; i < 12; ++i) {
        args[0] = -60.0f - RandomRange(60);
        args[1] = RandomRange(60) * 0.1f + 5;
        args[2] = RandomRange(2) + 5.0f;
        object.Spawn(900, object.position.x, object.position.y + RandomRange(high || debris ? 300 : 200),
                     object.direction, 1, args, 3);
    }
    if (debris) {
        for (int i = 0; i < object.action_data[2]; ++i) {
            args[0] = -70.0f - RandomRange(40);
            args[1] = RandomRange(70) * 0.1f + 10;
            args[2] = RandomRange(2) + 12.0f;
            object.Spawn(900, object.position.x, object.position.y + RandomRange(300), object.direction, 1,
                         args, 3);
        }
    }
}

__forceinline void CloseWave(Object& object, bool high, bool debris) {
    if (object.parameters[1] <= 0) {
        object.parameters[1] = 0;
        object.action_data[0] = 2;
        if (object.direction == 1) {
            WaveBurst(object, high, debris);
        }
        object.action_data[0] = 2;
        object.sequence_time = 0;
    }
    object.position.x = object.action_values[0] - object.direction * object.parameters[1];
    object.position.y = 0;
    if (object.sequence_time % 2 == 0) {
        float args[3] = {static_cast<float>(RandomRange(360)), static_cast<float>(RandomRange(4)), 7};
        object.Spawn(900, object.position.x, object.position.y, object.direction, 1 - 2 * (Sin(-args[0]) > 0),
                     args, 3);
    }
}

__forceinline bool SinkWave(Object& object, float bottom) {
    object.collision_limit = 0;
    object.position.y += object.speed.y;
    object.speed.y -= 0.35f;
    return !(object.position.y < bottom);
}

__forceinline bool ConvergingWave(Object& object, bool high) {
    if (object.fighter->IsHit()) {
        object.action_data[0] = 2;
    }
    if (!object.action_data[0]) {
        object.position.x = object.action_values[0] - object.direction * object.parameters[1];
        object.position.y *= 0.9f;
        if (object.sequence_time >= object.parameters[3]) {
            object.position.y = 0;
            object.action_data[0] = 1;
            object.fighter->PlayCharacterSound(106);
            object.collision_limit = 1;
        }
    }
    if (object.action_data[0] == 1) {
        object.parameters[1] -= object.action_values[2];
        object.action_values[2] += 0.5f;
        if (object.action_values[2] >= 12.5f) {
            object.action_values[2] = 12.5f;
        }
        CloseWave(object, high, false);
    }
    return object.action_data[0] != 2 || SinkWave(object, high ? -300.0f : -200.0f);
}

__forceinline void GrowDrill(Object& object) {
    object.scale.x += 0.1f;
    if (g_Difficulty == 3) {
        if (object.scale.x > 1.5f) {
            object.scale.x = 1.5f;
        }
    } else if (g_Difficulty == 2) {
        if (object.scale.x > 1.25f) {
            object.scale.x = 1.25f;
        }
    } else if (object.scale.x > 1) {
        object.scale.x = 1;
    }
    object.scale.y = object.scale.x;
}

__forceinline bool FollowDrill(Object& object) {
    if (object.fighter->sequence >= 5) {
        object.collision_limit = 0;
    }
    object.direction = object.fighter->direction;
    object.position.x = object.fighter->position.x + object.direction * object.fighter->attack_frame->effect_x;
    object.position.y = object.fighter->position.y - object.fighter->attack_frame->effect_y;
    return object.fighter->sequence != 6 || object.fighter->frame < 2;
}

__forceinline void ScatterLights(Object& object, bool strong, bool landing) {
    float args[3];
    if (landing) {
        object.fighter->PlayCharacterSound(151);
        args[0] = 0;
        args[1] = 0;
        args[2] = strong ? 6.0f : 3.0f;
        object.Spawn(930, object.position.x, object.GroundHeight(), object.direction, 1, args, 3);
        args[2] = 4;
        object.Spawn(930, object.position.x, object.GroundHeight(), object.direction, 1, args, 3);
    }
    for (int count = strong && !landing ? 15 : 4; count; --count) {
        args[0] = -static_cast<float>(RandomRange(180));
        args[1] = RandomRange(3) + (strong && !landing ? 6.0f : 5.0f);
        args[2] = strong ? 7.0f : 2.0f;
        object.Spawn(930, object.position.x + 10 - RandomRange(20), object.position.y + 10 - RandomRange(20),
                     object.direction, 1, args, 3);
    }
}

__forceinline bool RisingLight(Object& object) {
    Grow(object, object.action_values[0]);
    object.speed.y -= 0.1f;
    object.action_values[0] -= 0.3f;
    if (object.action_values[0] < 0.05f) {
        object.action_values[0] = 0.05f;
    }
    return object.sequence_time < 30 || Fade(object, 15);
}

__forceinline bool FinalLight(Object& object, float step, float size, bool graze) {
    if (object.fighter->IsHit()) {
        object.action_data[0] = 2;
        object.collision_limit = 0;
    }
    object.SetHue(object.sequence_time * 6);
    ++object.action_data[1];
    if (!object.action_data[0]) {
        object.scale.x += step;
        if (object.scale.x > size) {
            object.scale.x = size;
            object.collision_limit = 1;
            object.action_data[0] = 1;
        }
        object.scale.y = object.scale.x;
    }
    if (object.action_data[0] == 1) {
        if (graze) {
            object.CheckGraze(0);
        }
        if (object.collision != AttackObject::kNoContact || object.action_data[1] >= 300 ||
            object.fighter->story_countdown <= 0) {
            object.action_data[0] = 2;
            object.collision_limit = 0;
        }
    }
    if (object.action_data[0] == 2) {
        object.parameters[1] *= 0.95f;
        object.scale.y = object.scale.x *= 0.9f;
        StartMotion(object);
        if (object.scale.x < 0.5f && !Fade(object, 15)) {
            return false;
        }
    }
    return true;
}

__forceinline void BurstPillar(Object& object) {
    object.fighter->ShakeCamera(10);
    object.fighter->PlayCharacterSound(41);
    float args[3];
    for (float i = 0; i < 30; ++i) {
        args[0] = -static_cast<float>(RandomRange(180));
        args[1] = RandomRange(60) * 0.1f;
        args[2] = static_cast<float>(RandomRange(100) > 5);
        object.Spawn(941, object.position.x + 50 - RandomRange(100),
                     object.position.y - 200 + i * 50 + RandomRange(30), object.direction, 1, args, 3);
    }
}

__forceinline void OrbitSpiral(Object& object) {
    object.position.x =
        object.action_values[1] + Cos(-object.parameters[0]) * object.parameters[1] * object.direction;
    object.position.y = object.action_values[2] + Sin(-object.parameters[0]) * object.parameters[1];
}

__forceinline void RelayContact(Object& object, bool active) {
    if (!active) {
        object.collision_limit = 0;
    } else {
        if (!object.action_data[0] && object.collision != AttackObject::kNoContact) {
            object.fighter->collision = object.collision;
            object.action_data[0] = 1;
        }
    }
}

__forceinline bool SinkSpray(Object& object) {
    object.speed.y -= 0.5f;
    object.position.y += object.speed.y;
    return Fade(object, 7);
}

__forceinline void SprayRocks(Object& object) {
    float args[3];
    for (int i = 0; i < 10; ++i) {
        args[0] = -20.0f - RandomRange(140);
        args[1] = RandomRange(60) * 0.1f + 4;
        args[2] = 17;
        object.Spawn(989, object.position.x - 100 + RandomRange(200), object.position.y + RandomRange(140),
                     object.direction, 1, args, 3);
    }
}

__forceinline bool OnLeaf(const Object& object) {
    return object.fighter->attack_frame->unknown_a0[0] == 2 && object.fighter->action != 331;
}

__forceinline void ShowLeaf(Object& object) {
    object.shadow = true;
    object.channels.alpha = 255;
}

__forceinline void HideLeaf(Object& object) {
    object.shadow = false;
    object.channels.alpha = 0;
}

}  // namespace suwako_objects
