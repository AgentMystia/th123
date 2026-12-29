#pragma once

#include "fighters/iku_object_motion.h"

#include <cmath>

extern "C" __declspec(noinline) float __cdecl sqrtf(float);

namespace iku_objects {

__forceinline bool EvasionFlash(Object& object) {
    object.position.x = object.fighter->position.x;
    object.position.y = object.fighter->position.y + 100;
    object.rotation.z += 15;
    object.scale.y = object.scale.x += 0.05f;
    return Fade(object, 15);
}

__forceinline void GroundAura(Object& object) {
    if (object.sequence_time % 10 == 0) {
        float ring[3];
        ring[0] = static_cast<float>(RandomRange(360));
        ring[1] = 0;
        ring[2] = 1;
        if (RandomRange(100) > 50) {
            object.Spawn(857, object.position.x, object.position.y + 100, object.direction,
                         1, ring, 3);
        } else {
            object.Spawn(857, object.position.x, object.position.y + 100, -object.direction,
                         1, ring, 3);
        }
    }
    if (object.fighter->position.y == object.fighter->GroundHeight()) {
        if (object.channels.alpha <= 245) {
            object.channels.alpha += 10;
        } else {
            object.channels.alpha = 255;
        }
        if (object.sequence_time % 60 == 0) {
            for (int angle = 0; angle < 360; angle += 60) {
                float args[3];
                args[0] = angle + 30.0f + RandomRange(30);
                args[1] = 12;
                args[2] = 2;
                if (args[0] >= 0 && args[0] <= 180) {
                    object.Spawn(815, object.position.x, object.position.y, object.direction,
                                 1, args, 3);
                } else {
                    object.Spawn(815, object.position.x, object.position.y, object.direction,
                                 -1, args, 3);
                }
            }
        }
    } else if (object.channels.alpha > 10) {
        object.channels.alpha -= 10;
    } else {
        object.channels.alpha = 0;
    }
}

// The ring opens on the last slow tick. Its eight shots keep the launch point as their center.
__forceinline void OpenRing(Object& object) {
    object.fighter->PlayCharacterSound(2);
    float args[3];
    args[1] = 0;
    args[2] = 1;
    for (int angle = 0; angle < 360; angle += 45) {
        args[0] = static_cast<float>(angle);
        object.Spawn(850, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    args[2] = 4;
    object.Spawn(850, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(51);
    --object.lifetime;
}

__forceinline void OrbitRing(Object& object) {
    if (object.parameters[1] < 1) {
        object.parameters[1] = 1;
    }
    object.parameters[1] = (1 - object.action_values[2]) * 250;
    object.action_values[2] *= 0.96f;
    object.parameters[0] += 4;
    object.CheckGraze(0);
    object.CheckCancel(2);
    object.position.x = Cos(-object.parameters[0]) * object.parameters[1] * object.direction +
                        object.action_values[0];
    object.position.y = Sin(-object.parameters[0]) * object.parameters[1] + object.action_values[1];
    if (object.sequence_time >= 60 || object.collision_limit <= 0) {
        object.SetSequence(2);
        for (int i = 0; i < 6; ++i) {
            float args[3];
            args[0] = static_cast<float>(RandomRange(360));
            args[1] = RandomRange(6) + 6.0f;
            args[2] = 3;
            object.Spawn(850, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
        object.rotation.z = static_cast<float>(RandomRange(360));
    }
}

// The center stays fixed. Tangential speed is seven units per tick,
// independent of radius. The radial component points away from the center.
__forceinline void SpiralSpeed(Object& object) {
    float dx = object.position.x - object.action_values[0];
    float dy = object.position.y - object.action_values[1];
    float distance = sqrtf(dx * dx + dy * dy);
    object.speed.x = (object.direction * dy * 7 + dx * 1.5f) / distance;
    object.speed.y = (dy * 1.5f - object.direction * dx * 7) / distance;
    object.parameters[0] = -Atan2(object.speed.y, object.direction * object.speed.x);
}

__forceinline bool StarPoint(Object& object) {
    if (object.sequence_time % 60 == 0) {
        float ring[3] = {0, 0, 1};
        object.SpawnChild(861, object.position.x, object.position.y, object.direction, 1, ring, 3);
    }
    if (object.linked_parent->action_data[0] == 1) {
        object.action_data[0] = 1;
        object.collision_limit = 0;
        return false;
    }
    object.position.x = Cos(-object.parameters[0]) * object.parameters[1] * object.direction +
                        object.linked_parent->position.x;
    object.position.y = Sin(-object.parameters[0]) * object.parameters[1] +
                        object.linked_parent->position.y;
    object.parameters[0] += 2;
    object.parameters[1] += object.action_values[0];
    object.action_values[0] *= 0.97f;
    if (object.action_values[0] <= 2) {
        object.action_values[0] = 2;
    }
    if (object.sequence_time % 5 == 0) {
        float spark[3];
        spark[0] = static_cast<float>(RandomRange(360));
        spark[1] = RandomRange(7) + 4.0f;
        spark[2] = 3;
        object.Spawn(861, object.position.x, object.position.y, object.direction, 1, spark, 3);
    }
    return true;
}

// A point advances the angle before its outgoing edge reads the radius.
__forceinline bool StarEdge(Object& object) {
    if (object.linked_parent) {
        if (object.linked_parent->action_data[0]) {
            object.action_data[0] = 1;
            object.collision_limit = 0;
            return false;
        }
        object.scale.y += 0.05f;
        if (object.scale.y > 2) {
            object.scale.y = 2;
        }
        object.position.x = object.linked_parent->position.x;
        object.position.y = object.linked_parent->position.y;
        object.scale.x = Sin(72) * (object.linked_parent->parameters[1] / 100) * 2;
        object.rotation.z = object.parameters[0] = object.linked_parent->parameters[0] + 162;
        object.SetExtraBox(static_cast<int>(0 * object.scale.x),
                           static_cast<int>(10 * object.scale.y),
                           static_cast<int>(100 * object.scale.x),
                           static_cast<int>(-10 * object.scale.y),
                           static_cast<short>(object.rotation.z), 0, 0);
    } else {
        object.action_data[0] = 1;
    }
    if (object.collision) {
        if (object.action_data[1] <= 10) {
            ++object.action_data[1];
            return false;
        }
        if (object.collision_limit > 0 && ++object.action_data[1] >= 20) {
            object.action_data[1] = 0;
            object.collision = AttackObject::kNoContact;
        }
    }
    return true;
}

__forceinline void OpenStorm(Object& object) {
    object.action_data[0] = 1;
    float args[3];
    for (int angle = 0; angle < 360; angle += 45) {
        args[0] = angle + 22.5f + object.action_values[0];
        args[1] = 40;
        args[2] = 4;
        if (args[0] >= 0 && args[0] <= 180) {
            object.Spawn(853, object.position.x, object.position.y, object.direction, 1, args, 3);
        } else {
            object.Spawn(853, object.position.x, object.position.y, object.direction, -1, args, 3);
        }
    }
    args[0] = 0;
    args[1] = 0;
    args[2] = 2;
    object.SpawnChild(853, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 1;
    object.Spawn(853, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline bool StormCore(Object& object) {
    if (object.action_data[0] <= 1 && object.fighter->hp <= 0) {
        object.action_data[0] = 2;
    }
    if (!object.action_data[0]) {
        object.scale.y = object.scale.x += 0.25f;
        if (object.scale.x >= 1) {
            OpenStorm(object);
        }
    }
    if (object.action_data[0] == 1) {
        object.speed.y += 0.1f;
        if (object.speed.y > 1) {
            object.speed.y = 1;
        }
        if (object.sequence_time % 2 == 0) {
            object.rotation.z = static_cast<float>(RandomRange(360));
            object.scale.y = object.scale.x = ObjectSetup::RandomStep(10, 0.1f) + 2;
        }
        if (object.sequence_time >= 300) {
            object.action_data[0] = 2;
        }
    }
    if (object.action_data[0] == 2) {
        object.scale.y = object.scale.x *= 0.9f;
        if (!FadeColumn(object)) {
            return false;
        }
    }
    object.position.y += object.speed.y;
    return true;
}

// The field reports its last hit to the core. Both start fading on their next update.
__forceinline void StormField(Object& object) {
    if (object.sequence_time % 7 == 0) {
        float args[3] = {0, 0, 3};
        object.Spawn(853, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    object.scale.y = object.scale.x = (1 - object.action_values[0]) + 1;
    object.action_values[0] *= 0.9f;
    int left = static_cast<int>(-80 * object.scale.x);
    int right = static_cast<int>(80 * object.scale.x);
    object.SetExtraBox(left, right, right, left, 0, 0, 0);
    if (object.linked_parent) {
        if (object.linked_parent->action_data[0] == 1) {
            object.CheckGraze(0);
            if (object.collision && ++object.action_data[1] >= 5) {
                object.action_data[1] = 0;
                object.collision = AttackObject::kNoContact;
            }
            if (object.collision_limit <= 0) {
                object.linked_parent->action_data[0] = 2;
            }
        } else {
            object.action_data[0] = 1;
        }
    }
}

__forceinline void TrailAndSpark(Object& object) {
    SparkTrail(object, 856);
    if (object.sequence_time % 2 == 0) {
        ScatterSpark(object, 856);
    }
}

__forceinline void RandomFlash(Object& object) {
    if (RandomRange(100) <= 10) {
        float flash[3] = {0, 0, 7};
        object.Spawn(813, object.position.x, object.position.y, object.direction, 1, flash, 3);
    }
}

__forceinline void PauseForAim(Object& object) {
    object.collision_limit = 0;
    object.collision = AttackObject::kNoContact;
    object.SetSequence(3);
    object.cancel_count = 0;
    object.speed.x = 0;
    object.speed.y = 0;
}

__forceinline void AimAgain(Object& object) {
    object.fighter->PlayCharacterSound(13);
    object.parameters[0] = -Atan2(
        object.opponent->position.y + 100 - object.position.y,
        (object.opponent->position.x - object.position.x) * object.direction);
    object.collision_limit = 1;
    float spark[3];
    spark[0] = static_cast<float>(RandomRange(360));
    spark[1] = 0;
    spark[2] = 1;
    object.Spawn(856, object.position.x, object.position.y, object.direction, 1, spark, 3);
}

__forceinline void StrikeOffset(Object& object, int x, int y) {
    object.position.x = object.direction * x + object.fighter->position.x;
    object.position.y = object.fighter->position.y + y;
}

__forceinline void MatchFighter(Object& object) {
    object.direction = object.fighter->direction;
    object.position.x = object.fighter->position.x;
    object.position.y = object.fighter->position.y;
}

__forceinline bool StrikeFade(Object& object, unsigned char color_step) {
    if (!LoseAlpha(object, 5)) {
        return false;
    }
    if (object.channels.red >= color_step) {
        object.channels.red -= color_step;
        object.channels.green -= color_step;
    }
    return true;
}

} // namespace iku_objects
