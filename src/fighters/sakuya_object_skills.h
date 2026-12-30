#pragma once

#include "fighters/sakuya_object_motion.h"

namespace sakuya_objects {

__forceinline void Orbit(Object& object) {
    object.parameters[0] += 10;
    if (object.parameters[0] > 360) {
        object.parameters[0] -= 360;
    }
    object.position.x = object.fighter->position.x + object.direction * object.fighter->speed.x +
                        Cos(object.parameters[0]) * object.action_values[0] * object.direction;
    object.position.y = object.fighter->position.y + 125 + object.fighter->speed.y +
                        Sin(object.parameters[0]) * object.action_values[0] * 0.25f;
    if (object.parameters[0] >= 0 && object.parameters[0] <= 180) {
        object.layer = -1;
    } else {
        object.layer = 1;
    }
}

__forceinline bool OrbitLayer(Object& object, float spin) {
    object.rotation.z -= spin;
    object.action_values[0] += 15;
    if (object.action_values[0] > object.parameters[1]) {
        object.action_values[0] = object.parameters[1];
    }
    if (object.fighter->action >= 500 && object.fighter->action <= 503 &&
        object.fighter->sequence <= 2) {
        Orbit(object);
    } else {
        Orbit(object);
        if (!Dim(object, 20)) {
            return false;
        }
    }
    return true;
}

__forceinline bool OutsideWide(const Object& object) {
    return object.position.x > kStageWidth + 400 || object.position.x < -400 ||
           object.position.y > 1000 || object.position.y < -160;
}

__forceinline void FollowAngle(Object& object) {
    object.direction = object.linked_parent->direction;
    object.position.x = object.linked_parent->position.x;
    object.position.y = object.linked_parent->position.y;
    object.rotation.z = object.linked_parent->rotation.z;
}

__forceinline void Ricochet(Object& object, bool horizontal) {
    if (horizontal) {
        object.speed.x = -object.speed.x;
    } else {
        object.speed.y = -object.speed.y;
    }
    object.fighter->PlayCharacterSound(3);
    object.collision = AttackObject::kNoContact;
    object.NextSequence();
    object.rotation.z = -Atan2(object.speed.y, object.speed.x);
}

__forceinline void DeflectSkill(Object& object, float ratio) {
    object.NextFrame();
    object.fighter->PlayCharacterSound(3);
    object.sequence_time = 0;
    object.speed.x = -object.speed.x * ratio;
    object.speed.y = RandomRange(40) * 0.1f + 6;
}

__forceinline bool Blocked(const Object& object) {
    return object.collision == AttackObject::kBlocked || object.collision == AttackObject::kClashLost ||
           object.collision == AttackObject::kArmoredHit || object.collision == AttackObject::kClashWon;
}

__forceinline void MoveVerticalFirst(Object& object) {
    object.position.y += object.speed.y;
    object.position.x += object.direction * object.speed.x;
}

__forceinline void Tumble(Object& object) {
    if (object.action_data[0] < 5) {
        object.rotation.z += object.action_data[3];
    }
    if (object.action_data[0] > 4) {
        object.rotation.z -= object.action_data[3];
    }
    if (object.action_data[1] < 5) {
        object.rotation.x += object.action_data[4];
    }
    if (object.action_data[1] > 4) {
        object.rotation.x -= object.action_data[4];
    }
    if (object.action_data[2] < 5) {
        object.rotation.y += object.action_data[4];
    }
    if (object.action_data[2] > 4) {
        object.rotation.y -= object.action_data[4];
    }
}

__forceinline void AdvanceClockHand(Object& object) {
    if (!object.action_data[3]) {
        object.action_values[0] += object.parameters[1];
        object.parameters[1] -= 0.5f;
        if (object.parameters[1] <= 1) {
            object.parameters[1] = 1;
        }
    } else {
        object.parameters[1] -= 0.5f;
        object.action_values[0] += object.parameters[1];
        if (object.action_values[0] <= 0) {
            object.action_values[0] = 0;
        }
    }
    object.action_values[1] += object.direction * 3;
    object.position.x = object.action_data[0] +
        Cos(object.parameters[0] + object.action_values[1]) * object.action_values[0];
    object.position.y = object.action_data[1] +
        Sin(object.parameters[0] + object.action_values[1]) * object.action_values[0];
}

__forceinline void ScatterHand(Object& object) {
    // Subtracting eight before conversion can wrap to a large positive speed.
    object.speed.x = static_cast<float>(RandomRange(16) - 8);
    object.speed.y = RandomRange(40) * 0.1f + 6;
}

__forceinline bool HoldClock(Object& object) {
    if (object.frame_time == 0) {
        float args[] = {0, 0, 1};
        object.SpawnChild(815, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.parameters[0] == 0 && object.direction == 1 && object.collision) {
        if (++object.action_data[4] >= 5) {
            object.action_data[4] = 0;
            object.collision = AttackObject::kNoContact;
        }
    }
    if (object.sequence_time >= static_cast<int>(object.parameters[3]) +
                                object.fighter->skill_levels[4] * 15) {
        object.action_data[3] = 1;
    }
    if (object.collision_limit <= 0 ||
        (object.action_values[0] <= 0 && object.action_data[3]) ||
        ((object.fighter->action == 505 || object.fighter->action == 506) &&
         !object.fighter->sequence && !object.fighter->frame)) {
        object.SetFrame(3);
        object.fighter->PlayCharacterSound(3);
        object.sequence_time = 0;
        ScatterHand(object);
        return false;
    }
    return true;
}

__forceinline void FollowMovingParent(Object& object) {
    object.direction = object.linked_parent->direction;
    object.position.x = object.linked_parent->position.x + object.direction * object.linked_parent->speed.x;
    object.position.y = object.linked_parent->position.y + object.linked_parent->speed.y;
}

__forceinline void ClockSpark(Object& object) {
    float args[] = {object.rotation.z, 0, 5};
    object.Spawn(815, object.position.x, object.position.y, object.direction, 1, args, 3);
    FollowMovingParent(object);
}

__forceinline void StretchClock(Object& object) {
    object.scale.x += object.action_values[0];
    object.action_values[0] -= 0.1f;
    if (object.action_values[0] <= 0.02f) {
        object.action_values[0] = 0.02f;
    }
}

__forceinline bool DimClock(Object& object) {
    if (object.sequence_time >= 5) {
        if (object.channels.green >= 10) {
            object.channels.green -= 10;
            object.channels.blue -= 10;
        } else {
            object.channels.green = 0;
            object.channels.blue = 0;
            if (object.channels.alpha < 10) {
                return false;
            }
            object.channels.alpha -= 10;
        }
    }
    return true;
}

__forceinline void Bound(Object& object, bool horizontal) {
    object.fighter->PlayCharacterSound(3);
    if (horizontal) {
        object.speed.x = -object.speed.x;
    } else {
        object.speed.y = -object.speed.y;
    }
    if (!object.collision) {
        --object.collision_limit;
    }
    object.collision = AttackObject::kNoContact;
    object.rotation.z = -Atan2(object.speed.y, object.speed.x);
}

__forceinline void CheckEdges(Object& object) {
    if (object.direction * object.speed.x > 0 && object.position.x >= g_Camera.right) {
        Bound(object, true);
    }
    if (object.direction * object.speed.x < 0 && object.position.x <= g_Camera.left) {
        Bound(object, true);
    }
    if (object.speed.y > 0 && object.position.y >= g_Camera.top) {
        Bound(object, false);
    }
    if (object.speed.y < 0 && object.position.y <= g_Camera.bottom) {
        Bound(object, false);
    }
}

__forceinline bool LeftTable(const Object& object, int bottom) {
    return object.position.x > kStageWidth + 100 || object.position.x < -100 ||
           object.position.y > 900 || object.position.y < bottom;
}

__forceinline void EndRicochet(Object& object, bool fast) {
    object.NextFrame();
    object.fighter->PlayCharacterSound(3);
    object.ClearTrail();
    object.sequence_time = 0;
    if (fast) {
        object.speed.x *= -0.25f;
    } else {
        object.speed.x = -object.speed.x;
    }
    object.speed.y = RandomRange(40) * 0.1f + 6;
}

__forceinline void Redirect(Object& object, bool horizontal) {
    object.fighter->PlayCharacterSound(3);
    if (horizontal) {
        object.speed.x = -object.speed.x;
    } else {
        object.speed.y = -object.speed.y;
    }
    object.rotation.z = -Atan2(object.speed.y, object.speed.x);
    object.NextSequence();
    if (object.sequence == 6) {
        object.SetTrail(994, 6, 20, 2, kBlendAdd);
        object.speed.x *= 2;
        object.speed.y *= 2;
        object.action_values[0] = object.speed.x;
        object.action_values[1] = object.speed.y;
        object.parameters[0] = object.rotation.z;
        object.parameters[1] = 30;
        object.TurnTowardOpponent(0, 30, 100);
        StartMotion(object);
        object.rotation.z = object.parameters[0];
    }
    object.collision = AttackObject::kNoContact;
}

__forceinline void RicochetSpark(Object& object) {
    float args[] = {object.rotation.z, 0.3f, 8};
    object.Spawn(816, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline bool ReleaseAtFrame(const Object& object, short action) {
    return object.fighter->action == action && object.fighter->sequence == 0 && object.fighter->frame == 8;
}

__forceinline bool FollowFlight(Object& object) {
    if (!object.linked_parent) {
        return false;
    }
    object.direction = object.linked_parent->direction;
    if (object.linked_parent->frame != 2) {
        return false;
    }
    object.position.x = object.linked_parent->position.x + object.direction * object.linked_parent->speed.x;
    object.position.y = object.linked_parent->position.y + object.linked_parent->speed.y;
    object.direction = object.linked_parent->direction;
    return true;
}

__forceinline void FollowOrbit(Object& object) {
    object.direction = object.fighter->direction;
    object.parameters[0] += 1;
    object.parameters[1] += object.action_values[0];
    object.action_values[0] -= 0.5f;
    if (object.action_values[0] < 0) {
        object.action_values[0] = 0;
    }
    object.position.x = Cos(-object.parameters[0]) * object.parameters[1] * object.direction +
                        object.fighter->owner->position.x;
    object.position.y = object.fighter->owner->position.y -
                        Sin(-object.parameters[0]) * object.parameters[1] + 100;
}

__forceinline void LaunchOrbit(Object& object, short sequence, float speed) {
    object.parameters[0] = sequence == 7 ? 0.0f :
                           static_cast<float>(object.fighter->attack_frame->unknown_a0[1]);
    object.parameters[1] = speed;
    object.SetSequence(sequence);
    --object.fighter->orbit_count;
    object.fighter->release_orbit = false;
    object.ignore_time_stop = 0;
    object.rotation.z = object.parameters[0];
    if (sequence != 1) {
        AddLayer(object, 820, 2);
    }
    object.SetTrail(994, 4, sequence == 1 ? 4 : 8, 2, kBlendAdd);
}

__forceinline bool CancelOrbit(const Object& object) {
    return object.fighter->action >= 500 && object.fighter->action <= 699 &&
           object.fighter->action != 511 &&
           (object.fighter->action < 510 || object.fighter->action > 514 ||
            (object.fighter->sequence == 0 && object.fighter->frame == 0));
}

__forceinline void DeflectFlight(Object& object) {
    object.ClearTrail();
    object.NextFrame();
    object.fighter->PlayCharacterSound(3);
    object.sequence_time = 0;
    object.speed.x *= 0.5f;
    object.speed.y = RandomRange(40) * 0.1f + 6;
}

__forceinline bool Drop(Object& object) {
    object.speed.y -= 0.35f;
    return Dim(object, 10);
}

__forceinline void Fan(Object& object) {
    object.TurnTowardOpponent(0, 180, 100);
    object.fighter->PlayCharacterSound(17);
    float count = 3.0f + (object.fighter->skill_levels[9] >= 2) +
                  (object.fighter->skill_levels[9] >= 4);
    float args[3];
    args[2] = 1;
    for (float i = 0; i < count; ++i) {
        args[0] = object.parameters[0] + i * 10 + 20 - object.fighter->skill_levels[9] * 2;
        args[1] = 35 - i * 1.5f;
        object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
        const float offset = object.fighter->skill_levels[9] * 2;
        args[0] = object.parameters[0] - i * 10 - 20 + offset;
        object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    for (float i = 0; i < count - 1; ++i) {
        args[0] = object.parameters[0] + i * 10 + 25 - object.fighter->skill_levels[9] * 2;
        args[1] = 25 - i * 1.5f;
        object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
        const float offset = object.fighter->skill_levels[9] * 2;
        args[0] = object.parameters[0] - i * 10 - 25 + offset;
        object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void Spiral(Object& object) {
    int interval = 10;
    if (object.fighter->skill_levels[10] >= 2) {
        interval = 9;
    }
    if (object.fighter->skill_levels[10] >= 3) {
        interval = 8;
    }
    if (object.fighter->skill_levels[10] >= 4) {
        interval = 7;
    }
    if (++object.action_data[3] >= object.action_data[4] - 4 + interval) {
        float args[] = {object.parameters[0], 0, 2, object.sequence_time * 0.04f};
        object.Spawn(822, object.position.x, object.position.y, object.direction, 1, args, 4);
        object.action_data[4] += 2;
        object.action_data[3] = 0;
    }
}

__forceinline void ArmSpiral(Object& object) {
    if (object.channels.alpha <= 252) {
        object.channels.alpha += 3;
    } else {
        object.action_values[0] = 1;
        object.render_mode = kNormal;
        object.SetTrail(994, 4, 8, 2, kBlendAdd);
        object.channels.alpha = 255;
        object.action_data[0] = 1;
        object.collision_limit = 1;
    }
}

__forceinline void Brake(Object& object) {
    if (object.frame >= 0) {
        object.speed.x -= 0.5f;
        if (object.speed.x < 0) {
            object.speed.x = 0;
        }
    }
}

} // namespace sakuya_objects
