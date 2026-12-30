#pragma once

#include "fighters/yukari_object_motion.h"

namespace yukari_objects {

__forceinline void DropFrame(Object& object) {
    int frame = 10;
    if (object.fighter->skill_levels[0] >= 2) {
        frame = 8;
    }
    if (object.fighter->skill_levels[0] >= 4) {
        frame = 6;
    }
    if (!object.frame_time && object.frame == frame) {
        float args[] = {0, 0, 1};
        object.Spawn(810, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void DropImpact(Object& object) {
    object.ClearMask();
    object.speed.y = 0;
    object.position.y = object.GroundHeight();
    object.NextFrame();
    object.fighter->ShakeCamera(5);
    object.fighter->PlayCharacterSound(11);
    float args[3];
    args[2] = 4;
    for (float i = 0; i < 6; ++i) {
        args[0] = i * 60 - 20 + RandomRange(40);
        args[1] = RandomRange(8) + 20.0f;
        if (args[0] < 0 || args[0] > 180) {
            object.action_data[0] = -1;
        } else {
            object.action_data[0] = 1;
        }
        object.Spawn(810, object.position.x, object.position.y, object.direction,
                     static_cast<char>(object.action_data[0]), args, 3);
    }
    if (object.fighter->skill_levels[0] >= 3) {
        args[0] = 0;
        if (!object.collision) {
            args[0] = 1;
        }
        args[1] = 0.4f;
        args[2] = 5;
        object.Spawn(810, object.position.x, object.position.y, object.direction, -1, args, 3);
        args[2] = 6;
        object.Spawn(810, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void FanVolley(Object& object) {
    for (float i = 0; i < 7; ++i) {
        float args[] = {i * 10 - 30, 35, 1};
        object.Spawn(811, object.position.x + (Cos(-args[0]) * 100 - 100) * object.direction,
                     object.position.y + Sin(-args[0]) * 100, object.direction, 1, args, 3);
    }
}

__forceinline void BeamLine(Object& object) {
    float args[] = {static_cast<float>(RandomRange(360)), 80.0f - object.sequence_time, 1};
    object.Spawn(812, object.position.x + Cos(180 - args[0]) * 1280 * object.direction,
                 object.position.y + Sin(180 - args[0]) * 1280, object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(22);
}

__forceinline void ReleaseSpin(Object& object) {
    object.collision = AttackObject::kNoContact;
    if (object.fighter->skill_levels[5] >= 4) {
        object.collision_limit = 5;
    }
    if (object.fighter->skill_levels[5] <= 3) {
        object.collision_limit = 4;
    }
    if (object.fighter->skill_levels[5] <= 1) {
        object.collision_limit = 3;
    }
    object.sequence_time = 0;
    object.NextSequence();
}

__forceinline void SpinContact(Object& object) {
    if (object.collision == AttackObject::kClashLost) {
        object.collision_limit = 0;
    }
    if (!object.action_data[1]) {
        if (object.collision == AttackObject::kClashWon) {
            if (object.fighter->skill_levels[5] <= 3) {
                object.parameters[1] = 1;
            }
        } else {
            object.parameters[1] = 1;
        }
        ++object.action_data[1];
    } else if (++object.action_data[1] >= 10) {
        object.collision = AttackObject::kNoContact;
        object.action_data[1] = 0;
    }
}

__forceinline bool CloseGap(Object& object) {
    object.scale.x *= 0.85f;
    if (object.scale.x <= 0.01f) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline void AbsorbShot(Object& object) {
    object.collision = AttackObject::kNoContact;
    object.collision_limit = 1;
    ++object.fighter->stored_shots;
    if (object.fighter->skill_levels[2] >= 4) {
        ++object.fighter->stored_shots;
    }
    if (object.fighter->stored_shots >= 14) {
        object.fighter->stored_shots = 13;
    }
}

__forceinline void ReturnShot(Object& object) {
    object.fighter->PlayCharacterSound(1);
    float args[] = {static_cast<float>(RandomRange(360)), 12, 7};
    object.Spawn(820, object.position.x, object.position.y, object.direction, 1, args, 3);
    --object.fighter->stored_shots;
}

__forceinline void Accelerate(Object& object) {
    ++object.parameters[1];
    if (object.parameters[1] > 30) {
        object.parameters[1] = 30;
    }
}

__forceinline void AimReturnedShot(Object& object) {
    if (!object.sequence_time) {
        object.SetTrail(991, 20, 10, 1, kBlendAdd);
    }
    if (!object.action_data[0]) {
        object.parameters[1] -= 0.5f;
        if (object.parameters[1] < 0) {
            object.parameters[1] = 0;
            object.action_data[0] = 1;
            object.TurnTowardOpponent(0, 180, 100);
        }
    } else {
        Accelerate(object);
        object.TurnTowardOpponent(0, 0.5f, 100);
    }
}

__forceinline bool FadeOut(Object& object, int step) {
    if (object.channels.alpha > step) {
        object.channels.alpha -= step;
        return true;
    }
    --object.lifetime;
    return false;
}

__forceinline void TurnTrap(Object& object, float step) {
    if (object.parameters[1] == 1) {
        object.rotation.z += step;
    }
    if (object.parameters[1] == 2) {
        object.rotation.z -= step;
    }
}

__forceinline void TrapGlow(Object& object) {
    object.action_values[2] = Sin(object.sequence_time * 6.0f);
    if (object.sequence_time >= 15) {
        object.action_values[2] = 1;
    }
    object.scale.x = (Cos(object.sequence_time * 5.0f) * 0.25f + 0.75f) * object.action_values[2];
    object.scale.y = (Cos(object.sequence_time * 5.0f + 135) * 0.25f + 0.75f) * object.action_values[2];
    TurnTrap(object, 0.5f);
    if (object.sequence_time % 60 == 0) {
        // RandomRange returns unsigned. Keep the subtraction before conversion.
        float args[] = {static_cast<float>(RandomRange(360)), (RandomRange(10) - 5) * 0.2f, 4};
        object.SpawnChild(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void TrackTraps(Object& object) {
    if (object.parameters[1] == 1) {
        object.parameters[0] = -Atan2(object.fighter->trap_y[1] - object.position.y,
                                      object.direction * (object.fighter->trap_x[1] - object.position.x));
        object.fighter->trap_x[0] = object.position.x;
        object.fighter->trap_y[0] = object.position.y;
    }
    if (object.parameters[1] == 2) {
        object.parameters[0] = -Atan2(object.fighter->trap_y[0] - object.position.y,
                                      object.direction * (object.fighter->trap_x[0] - object.position.x));
        object.fighter->trap_x[1] = object.position.x;
        object.fighter->trap_y[1] = object.position.y;
    }
    if (object.fighter->skill_106_count >= 2 && !object.action_data[4]) {
        object.action_data[4] = 1;
    }
    if (object.action_data[4]) {
        ++object.action_data[4];
    }
}

__forceinline bool MergeTraps(Object& object) {
    if (object.SpawnOnHit(0, 2, 4)) {
        object.fighter->skill_106_count = 0;
        --object.lifetime;
        return false;
    }
    if (object.fighter->skill_106_count >= 2) {
        if (Square(object.fighter->trap_x[0] - object.fighter->trap_x[1]) +
            Square(object.fighter->trap_y[0] - object.fighter->trap_y[1]) <= Square(25)) {
            if (object.parameters[1] == 2) {
                float args[] = {0, 0, 2};
                object.Spawn(821, (object.position.x + object.fighter->trap_x[1]) * 0.5f,
                             (object.position.y + object.fighter->trap_y[1]) * 0.5f,
                             object.direction, 1, args, 3);
                object.fighter->PlayCharacterSound(20);
            }
            object.NextSequence();
            return false;
        }
        float x = (object.fighter->trap_x[0] + object.fighter->trap_x[1]) * 0.5f;
        float y = (object.fighter->trap_y[0] + object.fighter->trap_y[1]) * 0.5f;
        object.position.x = (object.position.x - x) * 0.9f + x;
        object.position.y = (object.position.y - y) * 0.9f + y;
    } else {
        object.fighter->skill_106_count = 0;
        object.NextSequence();
        return false;
    }
    return true;
}

__forceinline void TrapParticles(Object& object) {
    if (object.sequence_time % 3 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), RandomRange(20) + 10.0f, 5};
        object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence_time % 7 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), static_cast<float>(RandomRange(20) - 10), 6};
        object.SpawnChild(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void OpenWatcher(Object& object) {
    object.scale.x = 1;
    object.SetSequence(1);
    float args[] = {0, 0, 2, object.parameters[3]};
    object.SpawnChild(822, object.position.x, object.position.y, object.direction, 1, args, 4);
}

__forceinline void Brighten(Object& object) {
    if (object.channels.alpha <= 230) {
        object.channels.alpha += 25;
    } else {
        object.channels.alpha = 255;
    }
}

__forceinline float Aim(const Object& object) {
    return -Atan2(object.opponent->position.y + 100 - object.position.y,
                  object.direction * (object.opponent->position.x - object.position.x));
}

__forceinline void FireWatcher(Object& object, short action) {
    float args[] = {Aim(object), object.fighter->skill_levels[10] * 2.0f + 20, 5};
    object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(25);
    object.SetSequence(4);
}

__forceinline void FollowWatcher(Object& object) {
    object.position.x = object.linked_parent->position.x +
                        Cos(-object.linked_parent->parameters[0]) * 15 * object.direction;
    object.position.y = object.linked_parent->position.y + Sin(-object.linked_parent->parameters[0]) * 15;
    object.scale.y = object.scale.x = Sin(object.sequence_time * 3) * 0.1f + 0.95f;
}

__forceinline bool WatcherShot(Object& object, short action) {
    if (action == 822 && object.SpawnOnHit(0, 2, 3)) {
        --object.lifetime;
        return false;
    }
    float args[3];
    if (!object.collision_limit) {
        object.SetSequence(8);
        object.speed.y = object.speed.x = 0;
        for (int i = 0; i < 8; ++i) {
            args[0] = static_cast<float>(RandomRange(360));
            args[1] = RandomRange(13) + 5.0f;
            args[2] = 7;
            object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
        return false;
    }
    if (object.sequence_time % (action == 822 ? 3 : 10) == 0) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(4) + 2.0f;
        args[2] = 6;
        object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    StartMotion(object);
    Move(object);
    if (object.position.x > kStageWidth + 200 || object.position.x < -200 ||
        object.position.y > 1100 || object.position.y < -300) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline void WatcherSpark(Object& object) {
    object.scale.y = object.scale.x *= 0.99f;
    object.parameters[1] *= 0.98f;
    StartMotion(object);
    Move(object);
}

__forceinline void ExpandGate(Object& object) {
    object.scale.x += object.action_values[0];
    object.action_values[0] *= 0.9f;
}

__forceinline bool FollowGate(Object& object) {
    if (object.fighter->action == 560 || object.fighter->action == 561 ||
        object.fighter->action == 562 || object.fighter->action == 563) {
        object.FollowSource(0, 100);
        if (object.fighter->frame <= 4 && !object.fighter->sequence) {
            ExpandGate(object);
        }
        if (object.fighter->frame == 5 && !object.fighter->sequence) {
            object.scale.x *= 0.8f;
        }
        if (object.fighter->frame == 6 && !object.fighter->sequence) {
            --object.lifetime;
            return false;
        }
    } else {
        object.action_data[0] = 1;
    }
    return true;
}

__forceinline void Overhead(Object& object) {
    object.position.x = object.fighter->position.x + object.direction * object.fighter->speed.x;
    object.position.y = object.fighter->position.y + 130 + object.fighter->speed.y;
}

__forceinline void GroundGate(Object& object) {
    object.position.x = object.fighter->position.x;
    object.position.y = object.fighter->GroundHeight();
}

__forceinline bool WaitForLift(Object& object) {
    if (object.fighter->action == 565 || object.fighter->action == 566) {
        if (object.fighter->action == 566 && object.fighter->sequence == 1 && !object.fighter->frame) {
            object.SetSequence(8);
            return false;
        }
        GroundGate(object);
    }
    return true;
}

__forceinline bool LiftFighter(Object& object, float& offset, float& vertical, float gravity) {
    offset += vertical;
    object.position.y = object.fighter->position.y + offset;
    object.fighter->rotation.z = object.rotation.z;
    if (offset >= 0) {
        object.fighter->SetSequence(2);
        object.fighter->position.x = object.position.x;
        object.fighter->position.y = object.position.y;
        object.fighter->speed.y = vertical;
        object.fighter->gravity.y = gravity;
        --object.lifetime;
        return false;
    }
    return true;
}

} // namespace yukari_objects
