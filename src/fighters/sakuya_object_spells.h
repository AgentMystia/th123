#pragma once

#include "fighters/sakuya_object_skills.h"

extern "C" __declspec(noinline) float __cdecl sqrtf(float);

namespace sakuya_objects {

__forceinline void MoveSpark(Object& object) {
    object.position.x += object.direction * object.speed.x;
    object.position.y += object.speed.y * 0.25f;
}

__forceinline float Aim(const Object& object) {
    return -Atan2(object.opponent->position.y + 100 - object.position.y,
                  object.direction * (object.opponent->position.x - object.position.x));
}

__forceinline void TwoLayers(Object& object) {
    object.NextSequence();
    object.rotation.z = object.parameters[0] = Aim(object);
    float args[] = {object.parameters[0], 0, 4, 0};
    object.SpawnChild(850, object.position.x, object.position.y, object.direction, -1, args, 4);
    args[2] = 5;
    object.SpawnChild(850, object.position.x, object.position.y, object.direction, -1, args, 4);
    object.parameters[1] = 35;
}

__forceinline void Predict(Object& object) {
    object.position.x = object.linked_parent->position.x + object.direction * object.linked_parent->speed.x;
    object.position.y = object.linked_parent->position.y + object.linked_parent->speed.y;
    object.rotation.z = object.linked_parent->rotation.z;
}

__forceinline bool TimerFace(Object& object, short time) {
    if (time > 0 && object.action_data[0] == 0) {
        if (object.channels.alpha < 220) {
            object.channels.alpha += 25;
        } else {
            object.channels.alpha = 255;
        }
    } else {
        object.action_data[0] = 1;
    }
    if (object.action_data[0] == 1 && !Dim(object, 10)) {
        return false;
    }
    return true;
}

__forceinline void SplitKnives(Object& object) {
    --object.lifetime;
    float args[4];
    args[1] = 30;
    args[2] = 1;
    args[3] = 90;
    object.fighter->PlayCharacterSound(13);
    for (float i = 0; i < 3; ++i) {
        args[0] = object.parameters[0] + 15 - i * 15;
        object.Spawn(853, object.position.x, object.position.y, object.direction, 1, args, 4);
    }
    args[2] = 6;
    object.Spawn(853, object.position.x, object.position.y, object.direction, 1, args, 4);
    args[2] = 7;
    object.Spawn(853, object.position.x, object.position.y, object.direction, 1, args, 4);
}

// Two later bursts reuse the same spark sequences without supplying their angle.
// Keep that missing store for matching and give the ordinary build a neutral angle.
__forceinline void StartBurst(Object& object) {
    object.rotation.z = object.parameters[0];
    object.parameters[1] = 30;
    object.NextSequence();
    float args[4];
#ifndef TH123_MATCH_RETAIL_LAYOUT
    args[0] = 0;
#endif
    args[1] = 30;
    args[2] = 1;
    args[3] = 90;
    object.fighter->PlayCharacterSound(13);
    args[2] = 7;
    object.Spawn(853, object.position.x, object.position.y, object.direction, 1, args, 4);
    args[0] = object.rotation.z;
    args[2] = 11;
    object.SpawnChild(853, object.position.x, object.position.y, object.direction, -1, args, 4);
}

__forceinline void ReleaseBurst(Object& object) {
    object.fighter->PlayCharacterSound(57);
    object.NextSequence();
    object.TurnTowardOpponent(0, 180, 100);
    object.rotation.z = object.parameters[0];
    object.collision = AttackObject::kNoContact;
    object.collision_limit = 1;
    float args[4];
#ifndef TH123_MATCH_RETAIL_LAYOUT
    args[0] = 0;
#endif
    args[1] = 30;
    args[3] = 90;
    args[2] = 6;
    object.Spawn(853, object.position.x, object.position.y, object.direction, 1, args, 4);
    args[2] = 7;
    object.Spawn(853, object.position.x, object.position.y, object.direction, 1, args, 4);
}

__forceinline void CheckSpellEdges(Object& object) {
    if (object.direction * object.speed.x > 0 && object.position.x >= g_Camera.right) {
        Ricochet(object, true);
    }
    if (object.direction * object.speed.x < 0 && object.position.x <= g_Camera.left) {
        Ricochet(object, true);
    }
    if (object.speed.y > 0 && object.position.y >= g_Camera.top) {
        Ricochet(object, false);
    }
    if (object.speed.y < 0 && object.position.y <= 0) {
        Ricochet(object, false);
    }
}

__forceinline void Accelerate(Object& object, bool graze) {
    if (object.frame == 0) {
        StartMotion(object);
    } else {
        object.speed.y -= 0.5f;
    }
    object.parameters[1] += 0.5f;
    if (object.frame < 2) {
        if (graze) {
            object.CheckGraze(0);
        }
        if ((!graze && object.collision == AttackObject::kGrazed) ||
            object.collision == AttackObject::kBlocked || object.collision == AttackObject::kClashLost ||
            object.collision == AttackObject::kArmoredHit) {
            object.SetFrame(2);
            Rebound(object, 0.1f, 5);
        }
    }
}

__forceinline void SpellBounce(Object& object, bool horizontal, bool floor) {
    float args[] = {0, 0, 2, 0};
    object.Spawn(858, object.position.x, object.position.y, object.direction, 1, args, 4);
    object.fighter->PlayCharacterSound(56);
    if (horizontal) {
        object.speed.x = -object.speed.x;
    } else {
        object.speed.y = -object.speed.y;
    }
    object.collision = AttackObject::kNoContact;
    object.collision_limit = 1;
    if (floor) {
        ++object.action_data[0];
    }
    object.rotation.z = -Atan2(object.speed.y, object.speed.x);
}

__forceinline void GrowHalo(Object& object) {
    object.scale.x += 0.05f;
    if (object.scale.x >= 1) {
        object.scale.x = 1;
        object.scale.y = 1;
        object.action_data[0] = 1;
    }
    object.scale.y = object.scale.x;
}

__forceinline void HoldHalo(Object& object) {
    if (++object.action_data[1] >= 360) {
        object.action_data[0] = 2;
    }
    const float radius = object.scale.x * 90;
    if (sqrtf(Square(object.opponent->position.x - object.position.x) +
              Square(object.opponent->position.y + 100 - object.position.y)) < radius) {
        object.fighter->opponent_freeze_time = 2;
    }
}

__forceinline void MoveHalo(Object& object) {
    StartMotion(object);
    object.parameters[1] *= 0.9f;
    if (object.parameters[1] < 1) {
        object.parameters[1] = 1;
    }
    Move(object);
}

__forceinline bool HaloOutside(const Object& object) {
    return object.position.x > kStageWidth + 200 || object.position.x < -200 ||
           object.position.y > 1000 || object.position.y < -260;
}

__forceinline bool HaloLayer(Object& object) {
    if (!object.linked_parent) {
        return false;
    }
    object.position.x = object.linked_parent->position.x;
    object.position.y = object.linked_parent->position.y;
    object.scale.x = object.linked_parent->scale.x;
    object.scale.y = object.linked_parent->scale.y;
    object.channels.alpha = object.linked_parent->channels.alpha;
    return true;
}

__forceinline void HaloWave(Object& object) {
    StretchClock(object);
    if (object.sequence_time <= 3) {
        object.scale.y += 0.5f;
    } else {
        object.scale.y *= 0.9f;
    }
}

__forceinline void HaloRing(Object& object) {
    StretchClock(object);
    object.scale.y = object.scale.x;
    ObjectMotion::Accumulate(object.rotation.z, object.parameters[1]);
    object.parameters[1] *= 0.95f;
}

__forceinline void FireRay(Object& object, float sequence) {
    object.fighter->PlayCharacterSound(57);
    float args[3];
    args[0] = -Atan2(object.opponent->position.y + 100 - object.position.y,
                  object.direction * (object.opponent->position.x - object.position.x));
    args[1] = 80;
    args[2] = sequence;
    object.Spawn(860, object.position.x, object.position.y, object.direction, 1, args, 3);
}

enum Edge { kRightEdge, kLeftEdge, kTopEdge, kFloor };

__forceinline void ReflectRay(Object& object, Edge edge) {
    float args[] = {0, 0, 2};
    object.Spawn(860, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(56);
    if (edge == kRightEdge) {
        object.rotation.z = object.parameters[0] = RandomRange(120) - 60.0f - (object.direction == 1) * 180;
    } else if (edge == kLeftEdge) {
        object.rotation.z = object.parameters[0] = RandomRange(120) - 60.0f - (object.direction == -1) * 180;
    } else if (edge == kTopEdge) {
        object.rotation.z = object.parameters[0] = RandomRange(120) - 60.0f + 90;
    } else {
        object.rotation.z = object.parameters[0] = RandomRange(120) - 60.0f - 90;
    }
    StartMotion(object);
}

__forceinline void RayFlash(Object& object) {
    object.scale.y = object.scale.x += object.action_values[0];
    object.action_values[0] -= 0.1f;
    if (object.action_values[0] <= 0.005f) {
        object.action_values[0] = 0.005f;
    }
}

__forceinline void MoveRay(Object& object) {
    object.CheckGraze(0);
    if (object.collision) {
        object.action_data[0] = 5;
        if (++object.action_data[1] >= 3) {
            object.action_data[1] = 0;
            object.collision = AttackObject::kNoContact;
        }
    }
    if (!object.action_data[0]) {
        StartMotion(object);
    } else {
        --object.action_data[0];
        object.SetVelocity(object.parameters[0], object.parameters[1] * 0.02f);
    }
    float args[] = {object.rotation.z, 0, 7};
    object.Spawn(860, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void RestoreStop(Object& object) {
    if (object.fighter->time_stop == 0) {
        object.ignore_time_stop = 0;
    }
}

__forceinline void ArmFrozen(Object& object) {
    if (object.channels.alpha <= 250) {
        object.channels.alpha += 5;
    } else {
        object.channels.alpha = 255;
        object.action_data[0] = 1;
        object.render_mode = kNormal;
        object.collision_limit = 1;
    }
}

__forceinline void SpawnFrozen(Object& object) {
    float args[] = {object.parameters[0], 0, 1, object.sequence_time * 0.04f};
    object.Spawn(861, object.position.x, object.position.y, object.direction, 1, args, 4);
}

__forceinline void CenterOnOpponent(Object& object) {
    object.position.x = object.opponent->position.x;
    object.position.y = object.opponent->position.y + 100;
}

__forceinline void StopTime(Object& object) {
    object.action_data[1] = 1;
    object.fighter->PlayCharacterSound(53);
    object.fighter->freeze_time = 210;
    object.fighter->rate_bonus_time = 210;
    float args[] = {0, 0, 10};
    object.Spawn(862, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[1] = 0.5f;
    args[2] = 8;
    object.Spawn(862, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[0] = 0;
    args[1] = 0;
    args[2] = 0;
    object.Spawn(854, 640, 480, 1, -2, args, 3);
}

__forceinline void WindClock(Object& object) {
    if (object.action_values[0] < 90) {
        object.action_values[0] += 3;
        object.rotation.z = Cos(object.action_values[0]) * object.parameters[0];
        object.scale.y = object.scale.x = Sin(-object.action_values[0]);
    } else {
        object.rotation.z = 0;
        object.scale.x = 1;
        object.scale.y = 1;
        object.action_values[0] = 90;
        if (++object.action_data[0] >= 3) {
            StopTime(object);
        }
    }
}

__forceinline void CopyScale(Object& object) {
    object.scale.x = object.fighter->scale.x;
    object.scale.y = object.fighter->scale.y;
}

__forceinline void PlaceClockHand(Object& object) {
    float limit = object.linked_parent->action_data[0] / 30 * 30.0f;
    object.rotation.z += 10;
    CopyScale(object);
    if (object.rotation.z > limit) {
        object.rotation.z = limit;
    }
}

__forceinline void StartClock(Object& object) {
    object.action_data[0] = 1;
    float args[] = {720, 0, 1};
    object.Spawn(862, object.opponent->position.x, object.opponent->position.y + 100, 1, -1, args, 3);
}

__forceinline void ClockWaves(Object& object) {
    CenterOnOpponent(object);
    if (object.sequence_time % 60 == 0) {
        float args[] = {0, 0.5f, 8};
        object.Spawn(862, object.position.x, object.position.y, 1, 1, args, 3);
    }
    if (object.sequence_time % 20 == 0) {
        float args[] = {0, RandomRange(10) * 0.01f + 0.1f, 9};
        object.Spawn(862, object.position.x, object.position.y, 1, 1, args, 3);
    }
}

} // namespace sakuya_objects
