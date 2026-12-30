#pragma once

#include "fighters/udonge_object_skills.h"

namespace udonge_objects {

__forceinline void CopyImage(Object& object) {
    object.center.x = object.fighter->center.x;
    object.center.y = object.fighter->center.y;
    object.rotation.z = object.fighter->rotation.z;
    object.position.x = object.fighter->direction * object.parameters[1] +
                        object.fighter->position.x;
    object.position.y = object.fighter->position.y;
    object.direction = object.fighter->direction;
    object.attack_frame = object.fighter->attack_frame;
    object.frame_data = object.attack_frame;
    object.ApplyFrame();
}

__forceinline void Dim(Object& object, unsigned char amount) {
    if (object.channels.alpha > amount) {
        object.channels.alpha -= amount;
    } else {
        --object.lifetime;
    }
}

__forceinline bool Beam(Object& object, bool broad) {
    if (!object.frame) {
        object.SetExtraBox(static_cast<int>(-35 * object.scale.x),
                           static_cast<int>(75 * object.scale.x),
                           static_cast<int>(35 * object.scale.x),
                           static_cast<int>(-75 * object.scale.x),
                           static_cast<short>(object.parameters[0]), 0, 0);
        if (broad) {
            object.scale.x += 0.2f;
            if (object.scale.x >= 4) {
                object.scale.x = 4;
            }
            object.scale.y = object.scale.x;
        } else {
            object.scale.y = object.scale.x += 0.03f;
        }
        object.CheckGraze(0);
        if (object.collision) {
            if (object.collision_limit <= 0) {
                object.NextFrame();
                return false;
            }
            if (object.collision == AttackObject::kClashWon) {
                object.action_data[0] = 4;
            }
            if (object.collision == AttackObject::kClashLost) {
                object.collision_limit = 0;
            }
            if (++object.action_data[0] >= 4) {
                object.action_data[0] = 0;
                object.collision = AttackObject::kNoContact;
            }
        }
    }
    if (object.frame == 1) {
        object.parameters[1] -= 0.5f;
        if (object.parameters[1] < 0.5f) {
            object.parameters[1] = 0.5f;
        }
        if (!FadeRed(object, 10)) {
            return false;
        }
    }
    if (Outside(object)) {
        --object.lifetime;
        return false;
    }
    ObjectSetup::StartMotion(object);
    return true;
}

__forceinline bool BeamTrail(Object& object) {
    object.rotation.z += 12;
    if (!object.linked_parent) {
        --object.lifetime;
        return false;
    }
    object.position.x = object.linked_parent->position.x;
    object.position.y = object.linked_parent->position.y;
    object.scale.y = object.scale.x = object.linked_parent->scale.x;
    if (object.linked_parent->frame == 1) {
        return FadeRed(object, 10);
    }
    if (object.sequence_time % 5 == 0) {
        float args[] = {object.parameters[0], 1, 2, object.scale.x};
        object.Spawn(853, object.position.x, object.position.y, object.direction, 1, args, 4);
    }
    return true;
}

__forceinline void TimedBurst(Object& object) {
    object.fighter->PlayCharacterSound(2);
    float args[] = {0, 0, 1};
    object.Spawn(852, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 2;
    for (int i = 0; i < 4; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        const float increment = RandomRange(50) * 0.1f;
        args[1] = increment + 15;
        object.Spawn(852, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void Flicker(Object& object) {
    if (object.sequence_time % 2 == 0) {
        object.rotation.z = static_cast<float>(RandomRange(360));
    }
}

__forceinline bool DimSpark(Object& object, unsigned char amount) {
    if (object.channels.alpha <= amount) {
        --object.lifetime;
        return false;
    }
    object.channels.alpha -= amount;
    return true;
}

__forceinline bool Shards(Object& object, float acceleration) {
    object.rotation.z += object.action_values[0];
    object.action_values[0] *= 0.97f;
    if (!FadeRed(object, 5)) {
        return false;
    }
    object.speed.x += acceleration;
    object.speed.y *= 0.98f;
    Move(object);
    return true;
}

__forceinline bool FallingSpark(Object& object) {
    ObjectSetup::StartMotion(object);
    object.parameters[1] -= 0.5f;
    if (object.parameters[1] < 0.5f) {
        object.parameters[1] = 0.5f;
    }
    object.position.x += object.direction * object.speed.x;
    object.position.y += object.speed.y * 0.25f;
    object.rotation.z += object.action_values[1];
    object.scale.y = object.scale.x += 0.02f;
    return object.sequence_time < 0 || DimSpark(object, 5);
}

__forceinline void Drain(Object& object, bool strong) {
    float args[3];
    for (int i = 0; i < (strong ? 15 : 10); ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(60) * 0.1f + 4;
        args[2] = RandomRange(strong ? 5 : 4) + (strong ? 4.0f : 3.0f);
        object.Spawn(856, object.position.x + object.direction * (args[1] * 10 * Cos(-args[0])),
                     object.position.y + args[1] * 10 * Sin(-args[0]),
                     object.direction, 1, args, 3);
    }
    // Both spell variants set the final sequence here and again before
    // each spawn. The initial store is present even with ten fixed spawns.
    args[2] = 7;
    for (int i = 0; i < 10; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(100) * 0.1f + 6;
        args[2] = 7;
        object.Spawn(856, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    // Strong drain spends the gauge in two separate steps. Story opponents
    // under script control are exempt from both the cost and the timer.
    if ((object.collision == AttackObject::kHitContact ||
         object.collision == AttackObject::kArmoredHit) &&
        object.opponent->control_mode != Character::kStoryOpponent) {
        object.opponent->SpendCardGauge(Character::kCardCost);
        if (strong) {
            object.opponent->SpendCardGauge(Character::kCardCost);
        }
        object.opponent->timer_524 = strong ? 600 : 360;
    }
}

__forceinline bool DrainShot(Object& object) {
    if (Entered(object, 9)) {
        object.SetTrail(991, 15, 5, 1, kBlendAdd);
    }
    ObjectSetup::StartMotion(object);
    object.parameters[1] += 2.5f;
    if (object.parameters[1] >= 40) {
        object.parameters[1] = 40;
    }
    float args[] = {object.sequence_time * 10.0f, 0, 10};
    object.Spawn(857, object.position.x + object.direction * 20, object.position.y,
                 object.direction, 1, args, 3);
    object.CheckGraze(0);
    object.CheckCancel(3);
    if (object.collision) {
        float impact[] = {0, 0, 0};
        object.Spawn(857, object.position.x, object.position.y, object.direction, 1, impact, 3);
        object.fighter->PlayCharacterSound(55);
        --object.lifetime;
        return false;
    }
    if (object.position.x < -100 || object.position.x > kStageWidth + 100 ||
        object.position.y < -200 || object.position.y > 1280) {
        --object.lifetime;
        return false;
    }
    Move(object);
    return true;
}

__forceinline bool PoisonCloud(Object& object) {
    if (!object.action_data[0]) {
        if (object.channels.alpha <= 250) {
            object.channels.alpha += 5;
        } else {
            object.channels.alpha = 255;
        }
        if (object.opponent->position.y <= 200 && object.opponent->hp >= 3) {
            object.opponent->hp -= 2;
        }
        if (object.opponent->hp <= 0 || object.sequence_time >= 600) {
            object.action_data[0] = 1;
        }
    }
    if (object.action_data[0] == 1 && !Fade(object, 10)) {
        return false;
    }
    object.scale.y = Sin(object.sequence_time * 2.0f) * 0.1f + 3;
    return true;
}

__forceinline bool FadeGreen(Object& object) {
    if (object.channels.alpha < 6) {
        --object.lifetime;
        return false;
    }
    object.channels.blue -= 6;
    object.channels.red -= 6;
    object.channels.alpha -= 6;
    return true;
}

} // namespace udonge_objects
