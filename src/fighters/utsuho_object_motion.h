#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/object_motion.h"
#include "fighters/object_setup.h"
#include "fighters/utsuho.h"

namespace utsuho_objects {

typedef UtsuhoObject Object;

using ObjectMotion::AdvanceLifetime;
using ObjectMotion::Move;

__forceinline bool Entered(const Object& object, short sequence) {
    return !object.sequence_time && !object.frame_time && !object.frame &&
           object.sequence == sequence;
}

// Reaching alpha zero still draws this tick. Retire on the next decrement.
__forceinline bool Fade(Object& object, unsigned char amount) {
    if (object.channels.alpha >= amount) {
        object.channels.alpha -= amount;
        return true;
    }
    --object.lifetime;
    return false;
}

__forceinline bool Outside(const Object& object) {
    return object.position.x > kStageWidth + 100 || object.position.x < -100 ||
           object.position.y > 1000 || object.position.y < -100;
}

__forceinline void FollowParent(Object& object) {
    object.position.x = object.linked_parent->position.x;
    object.position.y = object.linked_parent->position.y;
}

__forceinline void ExpandPulse(Object& object) {
    object.scale.y = object.scale.x += object.parameters[1];
    object.parameters[1] -= 0.02f;
    if (object.parameters[1] <= 0.02f) {
        object.parameters[1] = 0.02f;
    }
}

__forceinline void ExpandFlare(Object& object, float damping) {
    object.scale.y = object.scale.x += object.action_values[0];
    object.action_values[0] *= damping;
    if (object.channels.alpha >= 8) {
        object.channels.alpha -= 8;
    } else {
        object.channels.alpha = 255;
        object.scale.x = 1;
        object.scale.y = 1;
        object.action_values[0] = 0.1f;
    }
}

__forceinline void Burst(Object& object) {
    object.fighter->PlayCharacterSound(1);
    object.NextSequence();
    object.speed.x = 0;
    object.speed.y = 0;
    object.scale.x = 1;
    object.scale.y = 1;
}

__forceinline void AimShot(Object& object) {
    object.direction = object.fighter->direction;
    object.speed.x = (object.fighter->position.x +
                      object.direction * object.fighter->attack_frame->effect_x -
                      object.position.x) * object.direction * 0.75f;
    object.speed.y = (object.fighter->position.y - object.fighter->attack_frame->effect_y -
                      object.position.y) * 0.75f;
}

__forceinline bool ShotOwner(const Object& object) {
    return object.fighter->action == 400 || object.fighter->action == 402 ||
           object.fighter->action == 404 || object.fighter->action == 406;
}

__forceinline void FireSpread(Object& object, int half_width, int count) {
    if (object.sequence_time % 2 == 0 && object.action_values[0] <= count - 1) {
        object.fighter->PlayCharacterSound(0);
        float args[] = {object.action_values[0] * 10 - half_width + object.fighter->aim_angle,
                        17.5f, 4};
        object.Spawn(800, object.position.x, object.position.y, object.direction, 1, args, 3);
        ++object.action_values[0];
    }
    if (object.action_values[0] >= count) {
        object.action_data[0] = 1;
    }
}

__forceinline void OrbitShot(Object& object, int step) {
    if (object.collision && ++object.action_data[0] >= 30) {
        object.action_data[0] = 0;
        object.collision = AttackObject::kNoContact;
    }
    object.SetOrbitPosition(150 - object.action_values[0],
                            object.sequence_time * static_cast<float>(step),
                            object.action_values[1], object.linked_parent->position.x,
                            object.linked_parent->position.y, 1, 0.5f);
    object.action_values[0] *= 0.95f;
    if (step > 0) {
        ++object.action_values[1];
    } else {
        --object.action_values[1];
    }
}

__forceinline void ReduceChannels(Object& object, int amount) {
    object.channels.alpha -= amount;
    object.channels.blue -= amount;
    object.channels.green -= amount;
}

__forceinline bool FadeToRed(Object& object, int amount) {
    if (object.channels.alpha >= amount) {
        ReduceChannels(object, amount);
        return true;
    }
    --object.lifetime;
    return false;
}

__forceinline void BeamSparks(Object& object, bool pair) {
    float args[3];
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = RandomRange(15) + 10.0f;
    args[2] = 3;
    object.Spawn(803, object.position.x, object.position.y, object.direction, 1, args, 3);
    if (pair) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(15) + 15.0f;
        object.Spawn(803, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline bool HoldingBeam(Object& object, short action, short end, short charged_end) {
    return object.fighter->action == action &&
           ((!object.fighter->sequence && object.fighter->frame < end) ||
            (object.fighter->sequence == 2 && object.fighter->frame < charged_end));
}

__forceinline bool AimBeam(Object& object) {
    if (HoldingBeam(object, 411, 17, 12)) {
        object.position.x = object.fighter->position.x + object.direction * 137;
        object.position.y = object.fighter->position.y + 136;
    } else if (HoldingBeam(object, 415, 17, 12)) {
        object.position.x = object.fighter->position.x + object.direction * 137;
        object.position.y = object.fighter->position.y + 149;
    } else if (HoldingBeam(object, 412, 14, 9)) {
        object.position.x = object.fighter->position.x + object.direction * 106;
        object.position.y = object.fighter->position.y + 161;
    } else if (HoldingBeam(object, 416, 17, 12)) {
        object.position.x = object.fighter->position.x + object.direction * 65;
        object.position.y = object.fighter->position.y + 43;
    } else {
        return false;
    }
    return true;
}

__forceinline void BeamBreak(Object& object, bool use_length) {
    for (int i = 0; i < 40; ++i) {
        object.CreateEffect(201, object.position.x + object.direction * i * 30 + RandomRange(15),
                            object.position.y, object.direction, 1);
        if ((use_length ? object.action_values[1] : object.scale.x * 256) > i * 30) {
            i = 40;
        }
    }
    --object.lifetime;
}

__forceinline void AccelerateCore(Object& object, short id) {
    object.parameters[1] += 1;
    if (object.parameters[1] >= 30) {
        object.parameters[1] = 30;
    }
    ObjectSetup::StartMotion(object);
    object.CheckGraze(0);
    if (id == 802 && object.collision == AttackObject::kClashLost) {
        object.collision_limit = 0;
    }
    if (object.collision == (id == 802 ? AttackObject::kClashWon : AttackObject::kClashLost) &&
        !object.action_data[0]) {
        object.parameters[1] = 2;
    }
    if (object.collision) {
        if (object.action_data[0] >= 3) {
            object.action_data[0] = 0;
            object.collision = AttackObject::kNoContact;
        }
        ++object.action_data[0];
    }
    if (object.collision_limit <= 0) {
        if (object.channels.alpha >= 7) {
            ReduceChannels(object, 7);
        }
        object.scale.x += 0.05f;
        object.scale.y *= 0.94f;
    } else {
        if (object.sequence_time % 4 == 0) {
            float args[] = {static_cast<float>(RandomRange(360)), object.parameters[0], 3};
            object.Spawn(id, object.position.x, object.position.y, object.direction, 1, args, 3);
        }
        if (object.sequence_time % 10 == 0) {
            float args[] = {0, 0, 4};
            object.Spawn(id, object.position.x + RandomRange(200) - 100,
                  object.position.y + RandomRange(200) - 100, object.direction, 1, args, 3);
        }
    }
}

__forceinline void GroundBurst(Object& object, bool pillar = false) {
    float args[] = {0, 0, 7};
    if (!pillar) {
        object.Spawn(821, object.position.x, object.GroundHeight(), object.direction, 1, args, 3);
    }
    args[2] = 8;
    object.Spawn(821, object.position.x, object.GroundHeight(), object.direction, -1, args, 3);
    for (float i = 0; i < 8; ++i) {
        args[0] = i * 45 + RandomRange(20);
        args[1] = RandomRange(5) + (pillar ? 25.0f : 15.0f);
        args[2] = 9;
        object.Spawn(821, object.position.x, object.GroundHeight(), object.direction,
                     1 - 2 * (Sin(args[0]) > 0), args, 3);
    }
}

__forceinline bool IsErupting(const Object& object) {
    return object.fighter->action == 500 || object.fighter->action == 501;
}

__forceinline void FinishAt(Object& object, short sequence) {
    AdvanceLifetime(object);
    if (Entered(object, sequence)) {
        --object.lifetime;
    }
}

__forceinline void FollowAnchor(Object& object) {
    object.position.x = object.fighter->position.x +
                        object.fighter->direction * object.fighter->attack_frame->effect_x;
    object.position.y = object.fighter->position.y - object.fighter->attack_frame->effect_y;
}

__forceinline bool IsRushing(const Object& object, short sequence) {
    return object.fighter->action >= 505 && object.fighter->action <= 508 &&
           object.fighter->sequence == sequence;
}

__forceinline void RushRing(Object& object, const float& gain, bool spell = false) {
    float x = object.fighter->position.x + object.direction * 45;
    float y = object.fighter->position.y + 115;
    if (spell) {
        object.direction = object.fighter->direction;
    }
    float angle;
    if (!object.fighter->hit_stop) {
        angle = object.sequence_time * (spell ? 22.5f : 11.25f) + object.parameters[0];
        object.action_values[0] += 0.15f;
        if (object.action_values[0] > (spell ? 2.0f : 1.5f)) {
            object.action_values[0] = spell ? 2.0f : 1.5f;
        }
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    else {
        // Retail skips the angle write during hit stop. The clock is frozen,
        // so the same calculation keeps the ring at its current phase.
        angle = object.sequence_time * (spell ? 22.5f : 11.25f) + object.parameters[0];
    }
#endif
    y += Sin(-angle) * 75;
    x += object.direction * (Cos(-angle) * 10);
    if (Cos(-angle) > 0) {
        object.layer = -1;
    } else {
        object.layer = 1;
    }
    object.rotation.z = Sin(-angle) * 30;
    object.scale.y = object.scale.x = 1 - Cos(-angle) * 0.15f;
    object.scale.x *= gain;
    object.scale.y *= gain;
    object.position.y = y;
    object.position.x = x;
}

__forceinline void DrawInSparks(Object& object) {
    const float x = object.fighter->position.x +
                    static_cast<float>(object.fighter->direction) *
                    object.fighter->attack_frame->anchor_x;
    const float y = object.fighter->position.y - object.fighter->attack_frame->anchor_y;
    object.rotation.z = static_cast<float>(RandomRange(360));
    object.speed.x = object.direction * ((x - object.position.x) * 0.5f);
    object.speed.y = (y - object.position.y) * 0.5f;
    float args[3];
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = RandomRange(10) * 0.1f + 0.5f;
    args[2] = 2;
    object.Spawn(812, object.position.x, object.position.y, object.direction, 1, args, 3);
    if (object.sequence_time % 3 == 0 && object.fighter->sequence < 3) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(10) * 0.1f + 0.5f;
        args[2] = 1;
        object.Spawn(812, object.position.x + 25 - RandomRange(50),
                     object.position.y + 25 - RandomRange(50), object.direction, 1, args, 3);
    }
}

__forceinline void ThrowSparks(Object& object) {
    if (object.fighter->sequence_time <= 60) {
        object.scale.y = object.scale.x = RandomRange(15) * 0.1f + 2.5f;
        if (object.sequence_time % 3 == 0) {
            float args[3];
            args[0] = -static_cast<float>(RandomRange(180));
            args[1] = RandomRange(25) + 25.0f;
            args[2] = 3;
            object.Spawn(812,
                         object.position.x + object.direction * (Cos(-args[0]) * (args[1] * 2)),
                         object.position.y + Sin(-args[0]) * (args[1] * 2),
                         object.direction, 1, args, 3);
        }
    } else {
        object.scale.y = object.scale.x *= 0.85f;
    }
}

__forceinline bool BeamOrigin(Object& object, bool angled = false) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    if (object.SpawnOnHit(0, angled ? 4 : 1, angled ? 5 : 4)) {
        --object.lifetime;
        return false;
    }
    if (object.linked_parent) {
        FollowParent(object);
        if (object.linked_parent->action_data[0]) {
            object.scale.y = object.scale.x *= 0.85f;
            if (object.scale.x < 0.01f) {
                --object.lifetime;
                return false;
            }
        } else if (!angled) {
            BeamSparks(object, false);
        }
    } else {
        object.scale.y = object.scale.x *= 0.85f;
        if (object.scale.x < 0.01f) {
            --object.lifetime;
            return false;
        }
    }
    return true;
}

__forceinline bool BeamTip(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    if (!object.linked_parent) {
        --object.lifetime;
        return false;
    }
    const float length = object.linked_parent->action_values[1];
    object.position.x = object.linked_parent->position.x +
        object.linked_parent->direction * (Cos(-object.linked_parent->rotation.z) * length);
    object.position.y = object.linked_parent->position.y +
        Sin(-object.linked_parent->rotation.z) * length;
    if (object.linked_parent->action_data[0]) {
        object.scale.x = object.scale.y *= 0.8f;
        if (object.scale.y <= 0.01f) {
            --object.lifetime;
            return false;
        }
    } else {
        BeamSparks(object, true);
    }
    return true;
}

__forceinline bool FadeEarly(Object& object, unsigned char amount) {
    if (object.channels.alpha > amount) {
        object.channels.alpha -= amount;
        return true;
    }
    --object.lifetime;
    return false;
}

__forceinline void ForwardPosition(Object& object) {
    object.position.x = object.fighter->position.x + object.direction * object.fighter->speed.x;
    object.position.y = object.fighter->position.y + object.fighter->speed.y;
    object.direction = object.fighter->direction;
}

__forceinline void MeleeSpark(Object& object) {
    float args[3];
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = ObjectSetup::RandomStep(10, 0.1f) + 1;
    args[2] = 2;
    object.Spawn(848, object.position.x + 100 - RandomRange(200),
                 object.position.y + 50 + RandomRange(150), object.direction, 1, args, 3);
}

__forceinline void PillarRise(Object& object) {
    object.action_values[0] += 20;
    object.scale.x = object.sequence_time % 2 * 0.1f + 1;
    object.scale.x *= object.action_values[1];
    object.action_values[1] += 0.2f;
    if (object.action_values[1] >= 1) {
        object.action_values[1] = 1;
    }
    object.CheckGraze(0);
    object.CheckCancel(3);
}

__forceinline void ShotBox(Object& object) {
    if (object.scale.x < 1) {
        object.scale.x += 0.1f;
    }
    object.scale.x += 0.025f;
    if (object.scale.x >= 2) {
        object.scale.x = 2;
    }
    object.scale.y = object.scale.x;
    object.SetExtraBox(static_cast<int>(-60 * object.scale.x),
                       static_cast<int>(10 * object.scale.y), 0,
                       static_cast<int>(-10 * object.scale.y),
                       static_cast<short>(object.parameters[0]), 0, 0);
}

} // namespace utsuho_objects
