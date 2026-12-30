#pragma once

#include "fighters/patchouli_object_spells.h"

namespace patchouli_objects {

__forceinline void StorySpark(Object& object, unsigned int chance) {
    if (RandomRange(100) <= chance) {
        float args[] = {static_cast<float>(RandomRange(360)), 1, 1};
        object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void StoryShot(Object& object) {
    float args[4];
    args[0] = object.parameters[0] + 70 + RandomRange(40);
    args[1] = RandomRange(10) * 0.1f + 2;
    args[2] = 2;
    switch (g_Difficulty) {
    case 3:
        object.action_data[1] = static_cast<short>(RandomRange(25) + 40);
        args[3] = 210;
        break;
    case 2:
        object.action_data[1] = static_cast<short>(RandomRange(30) + 50);
        args[3] = 120;
        break;
    case 1:
        object.action_data[1] = static_cast<short>(RandomRange(35) + 60);
        args[3] = 60;
        break;
    case 0:
        object.action_data[1] = 0;
        args[3] = 0;
        break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
    default:
        return;
#endif
    }
    object.Spawn(900, object.position.x, object.position.y, object.direction, 1, args, 4);
}

__forceinline void StoryContact(Object& object) {
    if (!object.collision_limit) {
        object.collision_limit = 1;
    }
    object.CheckGraze(0);
    object.CheckCancel(0);
    if (object.collision) {
        switch (g_Difficulty) {
        case 3:
            object.action_data[1] = 10;
            break;
        case 2:
            object.action_data[1] = 20;
            break;
        case 1:
            object.action_data[1] = 30;
            break;
        case 0:
            object.action_data[1] = 60;
            break;
        }
        if (object.action_data[2] > object.action_data[1]) {
            object.collision = AttackObject::kNoContact;
            object.action_data[2] = 0;
            object.collision_limit = 1;
        }
    }
}

__forceinline void StoryOrbit(Object& object) {
    object.position.x = object.linked_parent->position.x +
        Cos(-object.parameters[0] - object.linked_parent->parameters[0]) *
        object.linked_parent->parameters[1] * object.direction;
    object.position.y = object.linked_parent->position.y +
        Sin(-object.parameters[0] - object.linked_parent->parameters[0]) * object.linked_parent->parameters[1];
    if (object.linked_parent->action_data[0] == 0) {
        StorySpark(object, 10);
        if (object.action_data[1] > 0 && object.sequence_time % object.action_data[1] == 0) {
            StoryShot(object);
        }
    }
    if (object.linked_parent->action_data[0] == 1) {
        StorySpark(object, 20);
        StoryContact(object);
    }
}

__forceinline bool FadeOrbit(Object& object) {
    object.collision_limit = 0;
    object.scale.y = object.scale.x *= 0.98f;
    return FadeToRed(object, 10);
}

__forceinline void StoryParticle(Object& object) {
    object.action_values[1] += 0.2f;
    if (object.action_values[1] > 2) {
        object.action_values[1] = 2;
    }
    StartMotion(object);
    object.speed.y *= 0.2f;
    object.speed.y += object.action_values[1];
    object.parameters[1] *= 0.92f;
    if (object.parameters[1] < 1) {
        object.parameters[1] = 1;
    }
    Spin(object, 0.95f);
}

__forceinline void ChargeOrbit(Object& object) {
    object.parameters[1] += object.action_values[0];
    object.action_values[0] *= 0.95f;
    object.parameters[0] -= 10;
    object.position.x = object.fighter->position.x +
                        object.fighter->direction * object.fighter->attack_frame->effect_x;
    object.position.y = object.fighter->position.y - object.fighter->attack_frame->effect_y;
    if (object.fighter->action == 710) {
        if (object.fighter->sequence == 2 && object.fighter->frame == 3) {
            object.action_data[0] = 1;
            object.action_values[1] = -Atan2(object.opponent->position.y + 100 - object.position.y,
                                             object.direction * (object.opponent->position.x - object.position.x));
            object.action_values[2] = 10;
        }
    } else {
        object.action_data[0] = 2;
    }
}

__forceinline void LaunchOrbit(Object& object) {
    object.action_values[2] -= 0.05f;
    object.SetVelocity(object.action_values[1], object.action_values[2]);
    object.parameters[0] -= 20;
    if (object.action_values[2] < 0) {
        if (g_Difficulty == 1 || g_Difficulty == 0) {
            object.action_data[0] = 2;
        } else {
            if ((object.position.x > kStageWidth + 400 && object.direction == -1) ||
                (object.position.x < -400 && object.direction == 1) ||
                (object.position.y > 1280 && object.speed.y > 0) ||
                (object.position.y < -600 && object.speed.y < 0)) {
                object.action_data[0] = 2;
            }
        }
    }
}

__forceinline void StoryRain(Object& object) {
    object.scale.x += 0.05f;
    if (object.scale.x > 1) {
        object.scale.x = 1;
    }
    object.scale.y = object.scale.x;
    object.position.x = object.fighter->position.x +
                        Cos(-object.action_values[0]) * object.parameters[1] * object.direction;
    object.position.y = object.fighter->position.y + 100 + Sin(-object.action_values[0]) * object.parameters[1];
    object.action_values[0] = object.parameters[0] + object.parameters[3];
    object.parameters[3] *= 0.97f;
    float args[] = {object.action_values[0], 25, 1};
    object.Spawn(910, object.position.x, object.position.y, object.direction, 1, args, 3);
    switch (g_Difficulty) {
    case 3:
        if (object.sequence_time >= 300) {
            object.action_data[0] = 1;
        }
        break;
    case 2:
        if (object.sequence_time >= 240) {
            object.action_data[0] = 1;
        }
        break;
    case 1:
    case 0:
        if (object.sequence_time >= 180) {
            object.action_data[0] = 1;
        }
        break;
    }
}

__forceinline void SplitOrb(Object& object) {
    float args[3];
    if (object.parameters[3] == 0) {
        args[0] = 0;
        args[1] = 0;
        args[2] = 1;
        object.Spawn(920, object.position.x, object.position.y, object.direction, -1, args, 3);
    } else {
        args[0] = 0;
        args[1] = 0;
        args[2] = 2;
        object.Spawn(920, object.position.x, object.position.y, object.direction, -1, args, 3);
    }
}

__forceinline void OrbDust(Object& object, bool first) {
    float args[] = {0, 0, first ? 3.0f : 5.0f};
    object.Spawn(920, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = first ? 9.0f : 10.0f;
    for (int i = 0; i < 6; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        if (first) {
            args[1] = RandomRange(10) * 0.1f + 10;
        } else {
            args[1] = RandomRange(10) + 10.0f;
        }
        object.Spawn(920, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    object.fighter->PlayCharacterSound(62);
}

__forceinline void OrbShots(Object& object, bool first) {
    float args[] = {0, 0, first ? 3.0f : 5.0f};
    object.Spawn(920, object.position.x, object.position.y, object.direction, 1, args, 3);
    float count;
    float speed;
    switch (g_Difficulty) {
    case 3:
        count = 4;
        speed = 15;
        break;
    case 2:
        count = 4;
        speed = 12;
        break;
    case 1:
        count = 4;
        speed = 9;
        break;
    case 0:
        count = 4;
        speed = 6;
        break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
    default:
        return;
#endif
    }
    args[2] = first ? 7.0f : 8.0f;
    for (int i = 0; i < count; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(50) * 0.1f + speed;
        object.Spawn(920, object.position.x + RandomRange(200) - 100,
                     object.position.y + RandomRange(200) - 100, object.direction, 1, args, 3);
    }
    object.fighter->PlayCharacterSound(62);
}

__forceinline void StopOrbShot(Object& object) {
    object.collision_limit = 0;
    object.scale.x *= 3;
    object.scale.y *= 3;
    object.action_data[0] = 3;
}

__forceinline void AimOrbShot(Object& object) {
    object.action_data[0] = 2;
    object.collision_limit = 1;
    object.TurnTowardOpponent(0, 360, 100);
    object.rotation.z = object.parameters[0] += RandomRange(30) - 15.0f;
    object.action_values[2] = 0.3f;
}

__forceinline void OrbitOffset(Object& object) {
    object.position.x = object.action_values[1] + Cos(-object.parameters[0]) * object.parameters[1] * object.direction;
    object.position.y = object.action_values[2] + Sin(-object.parameters[0]) * object.parameters[1];
}

__forceinline void GuardOffset(Object& object, float height) {
    object.position.x = object.fighter->position.x + object.direction * 57;
    object.position.y = object.fighter->position.y + height;
}

} // namespace patchouli_objects
