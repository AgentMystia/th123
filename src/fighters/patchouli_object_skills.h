#pragma once

#include "fighters/patchouli_object_motion.h"

namespace patchouli_objects {

__forceinline void FireParticle(Object& object) {
    if (object.sequence_time % 6 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), RandomRange(50) * 0.1f, 5};
        object.Spawn(810, object.position.x + RandomRange(100) - 50,
                     object.position.y + RandomRange(100) - 50, object.direction, 1, args, 3);
    }
}

__forceinline void FirePair(Object& object) {
    if (object.sequence_time % 5 == 0) {
        float args[] = {Sin(object.sequence_time * 6.0f) * 70 - object.rotation.z, 15, 7};
        object.Spawn(810, object.position.x, object.position.y + Sin(object.sequence_time * 6.0f) * 50,
                     -object.direction, 1, args, 3);
        args[0] = -args[0] - object.rotation.z;
        args[1] = 15;
        args[2] = 7;
        object.Spawn(810, object.position.x,
                     object.position.y + Sin(-static_cast<float>(object.sequence_time) * 6) * 50,
                     -object.direction, 1, args, 3);
    }
}

__forceinline bool FireImpact(Object& object, int limit) {
    object.CheckGraze(0);
    object.CheckCancel(limit);
    if (object.collision || object.position.y <= object.GroundHeight()) {
        object.fighter->PlayCharacterSound(4);
        float args[] = {0, 0, 2};
        object.Spawn(810, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[2] = 3;
        object.Spawn(810, object.position.x, object.position.y, object.direction, 1, args, 3);
        --object.lifetime;
        return true;
    }
    return false;
}

__forceinline void SparkBox(Object& object) {
    object.SetExtraBox(static_cast<int>(-20 * object.scale.x), static_cast<int>(20 * object.scale.x),
                       static_cast<int>(20 * object.scale.x), static_cast<int>(-20 * object.scale.x),
                       0, 0, 0);
}

__forceinline void Spin(Object& object, float decay) {
    object.rotation.z += object.action_values[0];
    object.action_values[0] *= decay;
}

__forceinline void RiseSpark(Object& object) {
    Decelerate(object, 0.25f, 1);
    object.action_values[1] += 0.2f;
    if (object.action_values[1] > 4) {
        object.action_values[1] = 4;
    }
    object.speed.y += object.action_values[1];
}

__forceinline void FollowFighter(Object& object) {
    object.position.x = object.fighter->position.x + object.direction * object.parameters[0];
    object.position.y = object.fighter->position.y + object.parameters[1];
    if (object.collision) {
        object.fighter->collision = object.collision;
        Cooldown(object, 0, 10);
    }
}

__forceinline void RiseColumn(Object& object) {
    object.SetExtraBox(static_cast<int>(-35 * object.scale.x), 0,
                       static_cast<int>(35 * object.scale.x),
                       static_cast<int>(object.position.y - object.GroundHeight() + object.speed.y),
                       0, 0, 0);
    if (object.speed.y > 0) {
        object.speed.y -= 2;
        if (object.speed.y < 0) {
            object.speed.y = 0;
        }
        if (object.scale.y * 400 - object.position.y <= 100) {
            object.speed.y *= 0.5f;
        }
    }
}

__forceinline void ColumnSpray(Object& object) {
    if (object.sequence_time % 15 == 0) {
        float args[] = {0, object.scale.x, 2};
        object.Spawn(815, object.position.x, object.GroundHeight(), object.direction, 1, args, 3);
        args[2] = 3;
        object.Spawn(815, object.position.x, object.GroundHeight(), object.direction, -1, args, 3);
    }
}

__forceinline void StartColumn(Object& object) {
    object.fighter->PlayCharacterSound(5);
    float args[3];
    switch (object.fighter->skill_levels[1]) {
    case 0:
        args[0] = 1.25f;
        args[1] = 60;
        args[2] = 0;
        break;
    case 1:
        args[0] = 1.5f;
        args[1] = 60;
        args[2] = 0;
        break;
    case 2:
        args[0] = 1.75f;
        args[1] = 70;
        args[2] = 0;
        break;
    case 3:
        args[0] = 2;
        args[1] = 70;
        args[2] = 0;
        break;
    case 4:
        args[0] = 3;
        args[1] = 80;
        args[2] = 0;
        break;
#ifndef TH123_MATCH_RETAIL_LAYOUT
    default:
        return;
#endif
    }
    object.Spawn(815, object.position.x, object.GroundHeight(), object.direction, -1, args, 3);
    for (int i = 0; i < 6; ++i) {
        args[0] = -60.0f - RandomRange(60);
        args[1] = RandomRange(5) + 10.0f;
        args[2] = 5;
        object.Spawn(815, object.position.x, object.GroundHeight(), object.direction, -1, args, 3);
    }
}

__forceinline bool FadeToBlue(Object& object, int step) {
    if (object.channels.alpha >= step) {
        object.channels.alpha -= step;
        object.channels.green -= step;
        object.channels.red -= step;
        return true;
    }
    --object.lifetime;
    return false;
}

__forceinline void FloatBubble(Object& object) {
    object.speed.x = object.action_values[0];
    object.speed.y = object.action_values[1] + Sin(object.sequence_time * 2) * 2;
    object.action_values[0] *= 0.98f;
    object.action_values[1] *= 0.98f;
}

__forceinline void Sway(Object& object) {
    object.action_values[2] += 4;
    object.scale.x = (Sin(object.action_values[2]) * 0.05f + 1) * object.action_values[3];
    object.scale.y = (Sin(object.action_values[2] + 120) * 0.05f + 1) * object.action_values[3];
    if (object.frame == 0) {
        object.action_values[3] += 0.1f;
        if (object.action_values[3] > 1) {
            object.action_values[3] = 1;
        }
    }
}

__forceinline void BubbleParticle(Object& object, float* args, bool facing) {
    if (facing) {
        object.Spawn(816, object.position.x + Cos(-args[0]) * 60 * object.direction,
                     object.position.y + Sin(-args[0]) * 60, object.direction, 1, args, 3);
    } else {
        object.Spawn(816, object.position.x + Cos(-args[0]) * 60,
                     object.position.y + Sin(-args[0]) * 60, object.direction, 1, args, 3);
    }
}

__forceinline void BubbleRing(Object& object, float* args, bool hit) {
    for (float i = 0; i < 12; ++i) {
        args[0] = i * 30 + RandomRange(20);
        args[1] = RandomRange(5) + (hit ? 3.0f : 10.0f);
        args[2] = 2;
        BubbleParticle(object, args, hit);
    }
}

__forceinline void PopBubble(Object& object, bool hit) {
    object.fighter->PlayCharacterSound(13);
    if (hit) {
        object.NextSequence();
    }
    float args[3];
    BubbleRing(object, args, hit);
    if (hit) {
        object.speed.y = object.speed.x = 0;
    } else {
        --object.lifetime;
    }
}

__forceinline void ReleaseBubble(Object& object, bool large) {
    object.fighter->PlayCharacterSound(13);
    float args[3];
    BubbleRing(object, args, false);
    if (large || object.fighter->skill_levels[6] >= 2) {
        for (float i = 0; i < (large ? 8 : 6); ++i) {
            args[0] = i * (large ? 45 : 60) + RandomRange(40);
            args[1] = RandomRange(15) + 10.0f;
            args[2] = large ? 6.0f : 5.0f;
            BubbleParticle(object, args, true);
        }
    }
    --object.lifetime;
}

__forceinline void AttachBubble(Object& object) {
    object.fighter->PlayCharacterSound(13);
    object.action_values[0] = object.opponent->position.x - object.position.x + RandomRange(30) - 15;
    object.action_values[1] = object.opponent->position.y - object.position.y + RandomRange(30) - 15;
    object.NextSequence();
    object.scale.y = object.scale.x = 1;
    ++object.fighter->bubble_count;
    if (object.fighter->bubble_count == 10) {
        float args[] = {0, 0, 3};
        object.Spawn(817, object.opponent->position.x, object.opponent->position.y + 100,
                     object.direction, 1, args, 3);
    }
    object.speed.y = object.speed.x = 0;
}

__forceinline void FollowBubble(Object& object) {
    object.position.x = object.opponent->position.x - object.action_values[0];
    object.position.y = object.opponent->position.y - object.action_values[1];
    if (object.sequence_time >= object.fighter->skill_levels[11] * 120 + 780) {
        object.action_data[0] = 1;
        if (--object.fighter->bubble_count < 0) {
            object.fighter->bubble_count = 0;
        }
    }
    if (object.fighter->bubble_count >= 10) {
        object.action_data[0] = 1;
    }
}

__forceinline void InflateBubble(Object& object) {
    object.scale.x = (Sin(object.action_values[2]) * 0.05f + 1) * object.action_values[3];
    object.scale.y = (Sin(object.action_values[2] + 120) * 0.05f + 1) * object.action_values[3];
    object.action_values[2] += 4;
    object.action_values[3] += 0.1f;
    if (object.action_values[3] > 1) {
        object.action_values[3] = 1;
    }
    if (object.channels.alpha <= 225) {
        object.channels.alpha += 30;
    } else {
        object.channels.alpha = 255;
    }
}

__forceinline void BounceRight(Object& object) {
    if (object.direction * object.speed.x > 0 && object.position.x > kStageWidth - 40) {
        object.speed.x = -object.speed.x;
    }
}

__forceinline void DragBubble(Object& object) {
    object.speed.y -= 0.2f;
    if (object.speed.y < 1) {
        object.speed.y = 1;
    }
    if (object.speed.x > 0) {
        object.speed.x -= 0.1f;
        if (object.speed.x < 0) {
            object.speed.x = 0;
        }
    }
    if (object.speed.x < 0) {
        object.speed.x += 0.1f;
        if (object.speed.x > 0) {
            object.speed.x = 0;
        }
    }
    // Both wall checks in this action test the right edge.
    BounceRight(object);
    BounceRight(object);
}

__forceinline void HoldOpponent(Object& object, short delay, bool freeze) {
    object.opponent->recovery_delay = delay;
    object.opponent->SetAction(71);
    if (freeze) {
        object.opponent->hit_stop = 10;
    }
    object.opponent->position.x = object.position.x;
    object.opponent->position.y = object.position.y - 100;
    object.opponent->speed.y = object.opponent->speed.x = 0;
}

__forceinline void ReleaseOpponent(Object& object, bool timeout) {
    object.action_data[0] = 2;
    object.fighter->PlayCharacterSound(13);
    float args[3];
    for (float i = 0; i < 12; ++i) {
        args[0] = i * 30 + RandomRange(20);
        args[1] = RandomRange(5) + 10.0f;
        args[2] = 2;
        object.Spawn(817, object.position.x + Cos(-args[0]) * 60,
                     object.position.y + Sin(-args[0]) * 60, object.direction, 1, args, 3);
    }
    if (timeout) {
        object.opponent->limit = 100;
    }
    HoldOpponent(object, timeout ? 600 : 20, false);
    object.fighter->bubble_count = 0;
}

__forceinline void WindCharge(Object& object) {
    object.FollowSource(100, 110);
    object.rotation.z += 5;
    if (object.sequence_time % 5 == 0) {
        float args[] = {static_cast<float>(RandomRange(360)), 15, 2};
        object.SpawnChild(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence_time % 20 == 0) {
        float args[] = {static_cast<float>(object.sequence_time), 0, 1};
        object.SpawnChild(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void CancelWind(Object& object) {
    float args[] = {0.2f, 0, 4};
    object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    --object.lifetime;
}

__forceinline void WindRing(Object& object, float* args) {
    for (float i = 0; i < 8; ++i) {
        args[0] = i * 45 + RandomRange(20);
        args[1] = 15;
        args[2] = 7;
        if (args[0] <= 180) {
            object.Spawn(821, object.position.x, object.GroundHeight(), object.direction, 1, args, 3);
        } else {
            object.Spawn(821, object.position.x, object.GroundHeight(), object.direction, -1, args, 3);
        }
    }
}

__forceinline void ReleaseWind(Object& object) {
    float args[] = {0.2f, 5, 4};
    object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[0] = 0.4f;
    args[1] = 7;
    object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[0] = 0.6f;
    args[1] = 9;
    object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[0] = 0;
    args[1] = 100;
    args[2] = 3;
    object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(15);
    WindRing(object, args);
}

__forceinline void WindTrail(Object& object) {
    float args[] = {static_cast<float>(RandomRange(360)), 2, 5};
    object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = 1;
    object.Spawn(821, object.position.x - object.direction * 50,
                 object.position.y, object.direction, 1, args, 3);
}

__forceinline void WindImpact(Object& object, bool clash) {
    float args[] = {0, 0.5f, 6};
    object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
    if (clash) {
        args[0] = 40;
        args[1] = 15;
        if (object.fighter->skill_levels[7] >= 4) {
            args[1] = 30;
        }
        args[2] = 8;
        object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
        for (float i = 0; i < 3; ++i) {
            args[1] = 3;
            args[2] = 9;
            object.Spawn(821, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
    }
    WindRing(object, args);
}

__forceinline void WindAura(Object& object) {
    if (object.channels.alpha <= 235) {
        object.channels.alpha += 20;
    } else {
        object.channels.alpha = 255;
    }
    if (object.fighter->action == 547 || object.fighter->action == 548) {
        if (object.fighter->sequence <= 1 ||
            (object.fighter->sequence == 2 && object.fighter->frame <= 8)) {
            object.position.x = object.fighter->position.x;
            object.position.y = object.fighter->position.y;
        } else {
            object.action_data[0] = 1;
        }
    } else {
        object.action_data[0] = 1;
    }
}

__forceinline void AtEffect(Object& object) {
    object.position.x = object.fighter->position.x + object.direction * object.fighter->attack_frame->effect_x;
    object.position.y = object.fighter->position.y - object.fighter->attack_frame->effect_y;
}

__forceinline void AtOffset(Object& object) {
    object.position.x = object.fighter->position.x + object.action_values[0];
    object.position.y = object.fighter->position.y + object.action_values[1];
}

__forceinline bool ChargeShard(Object& object, int fade) {
    if (object.action_data[0] <= 1) {
        AtOffset(object);
    }
    if (!object.action_data[0]) {
        object.scale.y += 0.1f;
        if (object.scale.y > 1) {
            object.scale.y = 1;
        }
    }
    if (object.action_data[0] == 1 && !Fade(object, 5)) {
        return false;
    }
    if (object.action_data[0] == 2) {
        if (object.channels.alpha >= fade) {
            object.channels.alpha -= fade;
        } else {
            --object.lifetime;
            return false;
        }
    }
    return true;
}

__forceinline void ReleaseShard(Object& object) {
    object.scale.y = object.scale.x = 1;
    float args[] = {object.parameters[0], 0, 1};
    object.Spawn(825, object.position.x, object.position.y, object.direction, 1, args, 3);
    object.NextSequence();
    object.channels.alpha = 255;
}

__forceinline bool RedirectShard(Object& object) {
    if (object.action_data[0] == 0) {
        if ((object.collision == AttackObject::kHitContact || object.collision == AttackObject::kArmoredHit ||
             object.collision == AttackObject::kBlocked) && object.fighter->skill_levels[3] >= 1) {
            object.fighter->shard_redirect_time = 2;
            object.action_data[0] = 1;
        }
        if (object.action_data[0] == 0 && object.fighter->shard_redirect_time) {
            object.SetSequence(5);
            object.collision_limit = 0;
            object.collision = AttackObject::kNoContact;
            object.speed.y = object.speed.x = 0;
            return true;
        }
    }
    return false;
}

__forceinline void AimShard(Object& object) {
    object.rotation.z = object.action_values[2] =
        -Atan2(object.opponent->position.y + 100 - object.position.y,
               object.direction * (object.opponent->position.x - object.position.x));
    object.action_values[1] = 20;
    object.collision_limit = 1;
    object.collision = AttackObject::kNoContact;
}

__forceinline void PositionMask(Object& object) {
    object.mask->position.x = object.position.x;
    object.mask->position.y = object.GroundHeight();
}

__forceinline void DropBlade(Object& object) {
    object.SetMask(990);
    object.mask->scale.x = 10;
    object.mask->scale.y = 10;
    PositionMask(object);
    object.mask->direction = object.direction;
    object.SetSequence(2);
    object.fighter->PlayCharacterSound(20);
    float args[] = {object.parameters[0], 0.3f, 6};
    object.Spawn(827, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline bool WaitForRelease(Object& object) {
    if (!object.action_data[0]) {
        if (object.fighter->action < 570 || object.fighter->action > 574) {
            if (!object.action_data[1]) {
                object.SetSequence(5);
                return false;
            }
        } else {
            if (object.fighter->sequence == 2) {
                object.action_data[1] = 1;
            }
            if (object.fighter->sequence == 4 && object.fighter->charging) {
                object.action_data[0] = 1;
            }
        }
        if (object.action_data[1] && ++object.action_values[2] >= object.parameters[3]) {
            DropBlade(object);
            return false;
        }
    } else {
        if ((!object.fighter->input.buttons[1] || object.sequence_time >= 300) && object.sequence == 0) {
            object.action_data[1] = 1;
        }
        if ((!object.fighter->input.buttons[2] || object.sequence_time >= 300) && object.sequence == 1) {
            object.action_data[1] = 1;
        }
        if (object.action_data[1] && ++object.action_values[2] >= object.parameters[3]) {
            // The two charged releases use separate spawn argument arrays.
            if (object.sequence == 0) {
                DropBlade(object);
            } else {
                DropBlade(object);
            }
            return false;
        }
    }
    return true;
}

__forceinline void BladeTrail(Object& object) {
    float args[] = {object.parameters[0], 0, 8};
    object.Spawn(827, object.position.x, object.position.y, object.direction, -1, args, 3);
    object.parameters[1] += 1;
    object.rotation.z = object.parameters[0];
    StartMotion(object);
    object.CheckGraze(0);
}

__forceinline void FollowBlade(Object& object) {
    object.position.x = object.linked_parent->position.x +
                        object.linked_parent->direction * object.linked_parent->speed.x;
    object.position.y = object.linked_parent->position.y + object.linked_parent->speed.y;
    object.rotation.z = object.linked_parent->rotation.z;
}

__forceinline void RockFragments(Object& object, float height) {
    float args[3];
    for (float i = 0; i < 4; ++i) {
        args[0] = RandomRange(10) - (i * 40 + 20) - 5;
        args[1] = RandomRange(5) + 10.0f;
        args[2] = 5;
        object.Spawn(830, object.position.x, height ? object.position.y - height : object.position.y,
                     object.direction, 1, args, 3);
    }
}

__forceinline void RockDust(Object& object) {
    if (RandomRange(100) <= 5) {
        float args[] = {0, 3 - RandomRange(60) * 0.1f, 4};
        object.Spawn(830, object.position.x + RandomRange(100) - 50,
                     object.position.y + RandomRange(150), object.direction, 1, args, 3);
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

__forceinline void AdjustColumn(Object& object, float distance) {
    if (object.position.y >= object.mask->position.y - distance) {
        object.parameters[1] *= 0.5f;
    }
    if (object.position.y >= object.mask->position.y) {
        object.parameters[1] = 0;
    }
    if (object.parameters[1] <= 10) {
        object.collision_limit = 0;
    } else {
        float args[] = {static_cast<float>(RandomRange(360)), 1, 2};
        object.Spawn(831, object.position.x + 100 - RandomRange(200),
                     object.position.y + 150 + RandomRange(200), object.direction, 1, args, 3);
    }
}

__forceinline bool EarthColumn(Object& object, float distance, bool spell = false) {
    AdjustColumn(object, distance);
    if (spell) {
        object.CheckGraze(0);
    }
    object.CheckCancel(0);
    if (object.sequence_time >= 50) {
        object.rotation.z -= object.action_values[0];
        object.action_values[0] += 0.01f;
        object.speed.y -= 0.05f;
        if (!Fade(object, 5)) {
            return false;
        }
    } else {
        StartMotion(object);
    }
    return true;
}

__forceinline void MeleeOffset(Object& object, int x, int y) {
    object.direction = object.fighter->direction;
    object.position.x = object.fighter->position.x + object.direction * x;
    object.position.y = object.fighter->position.y + y;
}

__forceinline void MoveOffset(Object& object) {
    object.action_values[0] += object.direction * object.speed.x;
    object.action_values[1] += object.speed.y;
}

__forceinline void MovingMelee(Object& object, float step) {
    object.scale.x += 0.1f;
    if (object.scale.x > 1) {
        object.scale.x = 1;
    }
    object.scale.y = object.scale.x;
    StartMotion(object);
    Decelerate(object, step, 0.5f);
    MoveOffset(object);
    AtOffset(object);
}

__forceinline void RisingMelee(Object& object) {
    object.fighter->collision = object.collision;
    if (object.sequence_time >= 3) {
        if (object.sequence_time == 3) {
            object.collision_limit = 5;
        }
        if (object.collision_limit > 0 && object.collision) {
            Cooldown(object, 0, 7);
        }
        if (object.sequence_time % 3 == 0) {
            float args[] = {0, 0, 13};
            object.Spawn(848, object.position.x, object.position.y + 90, object.direction, 1, args, 3);
        }
    }
}

} // namespace patchouli_objects
