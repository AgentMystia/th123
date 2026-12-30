#pragma once

#include "fighters/sanae_object_motion.h"

namespace sanae_objects {

__forceinline void WindDust(Object& object, short id, float* args, int count, unsigned int range) {
    args[2] = 7;
    for (int i = 0; i < count; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(range) + 5.0f;
        object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void BurstWind(Object& object) {
    float args[3];
    args[2] = 4;
    object.fighter->PlayCharacterSound(102);
    for (float i = 0; i <= 4; ++i) {
        args[0] = i * 72 - 90;
        args[1] = 7.5f;
        object.Spawn(851, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    WindDust(object, 851, args, 8, 10);
    args[1] = 0.5f;
    args[2] = 3;
    object.Spawn(851, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 5;
    object.Spawn(851, object.position.x, object.position.y, object.direction, 1, args, 3);
    --object.lifetime;
}

__forceinline bool WindBlade(Object& object) {
    object.scale.x += 0.05f;
    if (object.scale.x > 1) {
        object.scale.x = 1;
    }
    object.scale.y = object.scale.x;
    object.SetExtraBox(static_cast<int>(-65 * object.scale.x),
                       static_cast<int>(-25 * object.scale.y),
                       static_cast<int>(20 * object.scale.x),
                       static_cast<int>(25 * object.scale.y),
                       static_cast<short>(object.parameters[0]), 0, 0);
    object.CheckGraze(3);
    if (object.sequence_time % 15 == 0) {
        float args[] = {object.parameters[0], 0, 6};
        object.Spawn(851, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.collision) {
        float args[] = {0, 0, 5};
        object.Spawn(851, object.position.x, object.position.y, object.direction, 1, args, 3);
        WindDust(object, 851, args, 5, 6);
        args[1] = 0.25f;
        args[2] = 3;
        object.Spawn(851, object.position.x, object.position.y, object.direction, 1, args, 3);
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline bool WindMote(Object& object, int delay) {
    object.scale.y = object.scale.x *= 0.995f;
    object.parameters[1] -= 0.5f;
    if (object.parameters[1] <= 1) {
        object.parameters[1] = 1;
    }
    ObjectSetup::StartMotion(object);
    if (object.sequence_time >= delay) {
        object.scale.y = object.scale.x *= 0.98f;
        if (!Fade(object, 10)) {
            return false;
        }
    }
    return true;
}

__forceinline void WindLink(Object& object) {
    object.action_values[0] = Sin(72) * object.fighter->action_values[0] * 2;
    object.action_values[1] -= 6;
    if (object.linked_parent) {
        object.position.x = object.linked_parent->position.x;
        object.position.y = object.linked_parent->position.y;
        if (object.linked_parent->action_data[0] && object.action_data[0] <= 1) {
            object.action_data[0] = 2;
        }
    } else {
        object.action_data[0] = 2;
        object.collision_limit = 0;
    }
    if (!object.action_data[0]) {
        object.scale.y += 0.1f;
        if (object.scale.y > 1) {
            object.action_data[0] = 1;
            object.scale.y = 1;
            object.collision_limit = 1;
        }
    }
    if (object.action_data[0] == 1) {
        object.SetExtraBox(0, static_cast<int>(-25 * object.scale.y),
                           static_cast<int>(object.action_values[0]),
                           static_cast<int>(25 * object.scale.y),
                           static_cast<short>(object.parameters[0]), 0, 0);
        object.CheckGraze(0);
        if (object.collision && ++object.action_data[1] > 5) {
            object.action_data[1] = 0;
            object.collision_limit = 1;
            object.collision = AttackObject::kNoContact;
        }
        object.scale.y += 0.1f;
        if (object.scale.y > 2) {
            object.scale.y = 2;
        }
    }
}

__forceinline void RandomSpin(Object& object) {
    if (object.sequence_time % 4 == 0) {
        object.rotation.z = static_cast<float>(RandomRange(360));
    }
}

__forceinline void PillarBox(Object& object) {
    object.SetExtraBox(static_cast<int>(-40 * object.scale.x),
                       static_cast<int>(-260 * object.scale.y),
                       static_cast<int>(40 * object.scale.x), 0, 0, 0, 0);
}

__forceinline bool PillarWave(Object& object) {
    if (object.sequence_time % 20 == 0) {
        object.fighter->PlayCharacterSound(105);
        object.action_data[0] = 1;
        if (++object.action_data[1] >= 10) {
            --object.lifetime;
            return false;
        }
        object.action_values[0] = 0;
        object.action_values[1] = 1.25f;
    }
    if (object.action_data[0] > 0) {
        if (object.action_data[0] % 4 == 1) {
            float args[] = {0, object.action_values[1], 0};
            if (object.action_data[0] == 1) {
                object.Spawn(854, object.position.x, object.position.y,
                             object.direction, 1, args, 3);
            } else {
                object.Spawn(854, object.position.x + object.action_values[0] * 60,
                             object.position.y, object.direction, 1, args, 3);
                object.Spawn(854, object.position.x - object.action_values[0] * 60,
                             object.position.y, object.direction, 1, args, 3);
            }
            object.action_values[0] += 1;
            object.action_values[1] -= 0.25f;
            if (object.action_values[1] < 0.25f) {
                object.position.x += object.direction * 120;
                object.action_data[0] = 0;
                return false;
            }
        }
        ++object.action_data[0];
    }
    return true;
}

__forceinline bool MovingPillar(Object& object) {
    if (object.collision == AttackObject::kClashCanceled) {
        --object.lifetime;
        return false;
    }
    if (!object.frame_time && object.frame == 2) {
        PillarBox(object);
    }
    if (!object.frame_time && object.frame == 11 && object.linked_parent) {
        object.linked_parent->collision_limit = 0;
    }
    object.CheckGraze(0);
    ObjectSetup::StartMotion(object);
    object.parameters[1] *= 0.9f;
    object.speed.y *= 0.2f;
    object.position.y += object.speed.y;
    object.position.x += object.direction * object.speed.x;
    return true;
}

__forceinline void WindRipple(Object& object) {
    float args[3];
    args[0] = 0;
    args[1] = RandomRange(20) * 0.1f;
    args[2] = 3;
    object.Spawn(856, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void WindRain(Object& object) {
    object.speed.y += 0.025f;
    if (object.sequence_time % 5 == 0) {
        WindRipple(object);
    }
    if (object.sequence_time <= 150 && object.sequence_time % 3 == 0) {
        object.fighter->PlayCharacterSound(110);
        object.action_values[0] += 0.5f;
        float args[3];
        args[0] = object.action_values[0] + 110 -
                  RandomRange(static_cast<int>(object.action_values[0] + 20) * 2);
        args[1] = RandomRange(5) + 15.0f;
        args[2] = 4;
        object.Spawn(856, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence_time >= 170) {
        object.action_data[0] = 1;
    }
}

__forceinline bool RainBlade(Object& object) {
    object.scale.x += 0.05f;
    if (object.scale.x > object.action_values[0]) {
        object.scale.x = object.action_values[0];
    }
    object.scale.y = object.scale.x;
    object.SetExtraBox(static_cast<int>(-65 * object.scale.x),
                       static_cast<int>(-15 * object.scale.y),
                       static_cast<int>(20 * object.scale.x),
                       static_cast<int>(15 * object.scale.y),
                       static_cast<short>(object.parameters[0]), 0, 0);
    object.CheckGraze(3);
    if (object.collision || object.position.y <= object.GroundHeight()) {
        float args[] = {0, 0, 5};
        object.Spawn(856, object.position.x, object.position.y, object.direction, 1, args, 3);
        WindDust(object, 856, args, 5, 6);
        args[1] = 0.25f;
        args[2] = 3;
        object.Spawn(856, object.position.x, object.position.y, object.direction, 1, args, 3);
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline void SkyLayer(Object& object, float sequence) {
    float args[3];
    args[0] = static_cast<float>(RandomRange(60));
    args[1] = RandomRange(10) * 0.1f;
    args[2] = sequence;
    object.SpawnChild(857, object.position.x, object.position.y + 480,
                      1 - 2 * (RandomRange(100) >= 50), 1, args, 3);
}

__forceinline bool SkyPulse(Object& object, bool reverse) {
    if (!object.action_data[0]) {
        if (!object.linked_parent || object.linked_parent->action_data[0]) {
            object.action_data[0] = 1;
        }
        object.action_values[0] += 0.05f;
        if (object.action_values[0] > 0.5f) {
            object.action_values[0] = 0.5f;
        }
        if (reverse) {
            object.scale.y = object.scale.x =
                (Sin(-static_cast<float>(object.sequence_time) * 6) * 0.075f + 0.25f) *
                object.action_values[0];
            object.rotation.z -= 0.5f;
        } else {
            object.scale.y = object.scale.x =
                (Sin(object.sequence_time * 6.0f) * 0.05f + 0.25f) * object.action_values[0];
            object.rotation.z += 1;
        }
        return true;
    }
    object.scale.y = object.scale.x += 0.1f;
    return Fade(object, 12);
}

__forceinline bool ReleasedRay(const Object& object) {
    return object.fighter->action == 610 && object.fighter->sequence == 3 &&
           object.fighter->frame >= 10;
}

__forceinline void RayHead(Object& object) {
    float args[4];
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = RandomRange(10) + 10.0f;
    args[2] = 1;
    args[3] = static_cast<float>(object.sequence_time);
    object.Spawn(860, object.position.x, object.position.y, object.direction, 1, args, 4);
    if (object.fighter->action != 610) {
        object.action_data[0] = 2;
    }
    if (object.direction == 1) {
        if (object.position.x > kStageWidth + 100) {
            object.speed.x = 0;
            object.parameters[1] = 0;
            object.action_data[0] = 1;
        }
    } else if (object.position.x < -100) {
        object.speed.x = 0;
        object.parameters[1] = 0;
        object.action_data[0] = 1;
    }
    if (object.position.y < -160) {
        object.speed.y = 0;
        object.parameters[1] = 0;
        object.action_data[0] = 1;
    }
}

__forceinline bool RayBody(Object& object, bool overlay) {
    object.action_values[0] = 1380;
    object.action_values[1] -= 6;
    if (overlay && object.linked_parent && object.action_data[0] <= 1 &&
        object.linked_parent->action_data[0] == 2) {
        object.action_data[0] = 2;
    }
    if (!object.action_data[0]) {
        object.scale.y += 0.1f;
        if (object.scale.y > 0.5f) {
            object.action_data[0] = 1;
            object.scale.y = 0.5f;
            object.collision_limit = overlay ? 1 : 11;
        }
    }
    if (object.action_data[0] == 1) {
        if (!overlay) {
            object.SetExtraBox(0, static_cast<int>(-25 * object.scale.y),
                               static_cast<int>(object.action_values[0]),
                               static_cast<int>(25 * object.scale.y),
                               static_cast<short>(object.parameters[0]), 0, 0);
            object.CheckGraze(3);
            if (object.collision && ++object.action_data[1] > 10) {
                object.action_data[1] = 0;
                object.collision = AttackObject::kNoContact;
            }
            if (object.collision_limit <= 0 || object.sequence_time >= 480) {
                object.action_data[0] = 2;
            }
        }
        object.scale.y += 0.1f;
        if (object.scale.y > 2) {
            object.scale.y = 2;
        }
    }
    if (object.action_data[0] >= 2) {
        if (!overlay) {
            object.collision_limit = 0;
        }
        object.scale.y *= 0.95f;
        return Fade(object, 15);
    }
    return true;
}

__forceinline void ExtendGlow(Object& object) {
    object.action_values[0] -= 0.05f;
    if (object.action_values[0] < 0.01f) {
        object.action_values[0] = 0.01f;
    }
    object.scale.y = object.scale.x += object.action_values[0];
}

__forceinline void GroundColumns(Object& object) {
    if (object.sequence_time >= 0 && object.sequence_time % 3 == 0 &&
        object.sequence_time <= 15) {
        if (object.position.x + object.direction * object.sequence_time * 20 >= -100 &&
            object.position.x + object.direction * object.sequence_time * 20 <= kStageWidth + 100) {
            float args[] = {0, 0, 3, 0};
            object.Spawn(863, object.position.x + object.direction * object.sequence_time * 20,
                         object.position.y, object.direction, 1, args, 4);
        }
        if (object.position.x - object.direction * object.sequence_time * 20 >= -100 &&
            object.position.x - object.direction * object.sequence_time * 20 <= kStageWidth + 100) {
            float args[] = {0, 0, 3, 0};
            object.Spawn(863, object.position.x - object.direction * object.sequence_time * 20,
                         object.position.y, object.direction, 1, args, 4);
        }
    }
}

} // namespace sanae_objects
