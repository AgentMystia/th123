#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/marisa.h"
#include "fighters/object_motion.h"
#include "fighters/object_setup.h"

namespace marisa_objects {

typedef MarisaObject Object;

using ObjectMotion::AdvanceLifetime;
using ObjectMotion::Move;
using ObjectSetup::StartMotion;

__forceinline bool FirstTick(const Object& object) {
    return !object.sequence_time && !object.frame_time && !object.frame;
}

__forceinline bool Entered(const Object& object, short sequence) {
    return FirstTick(object) && object.sequence == sequence;
}

__forceinline bool Outside(const Object& object) {
    return object.position.x > kStageWidth + 100 || object.position.x < -100 ||
           object.position.y > 1000 || object.position.y < -100;
}

__forceinline bool StarExpired(Object& object) {
    return object.frame_time > 180 || object.collision || object.position.y <= object.GroundHeight();
}

// Some sprites keep a final frame with zero alpha.
__forceinline bool DimAlpha(Object& object, int amount) {
    if (object.channels.alpha < amount) {
        return false;
    }
    object.channels.alpha -= amount;
    return true;
}

__forceinline bool DrainAlpha(Object& object, int amount) {
    if (!DimAlpha(object, amount)) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline bool Dim(Object& object, int amount) {
    if (object.channels.alpha <= amount) {
        return false;
    }
    object.channels.alpha -= amount;
    return true;
}

__forceinline bool Fade(Object& object, int amount) {
    if (!Dim(object, amount)) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline void Grow(Object& object, float step) {
    object.scale.x += step;
    object.scale.y += step;
}

__forceinline void Shrink(Object& object, float ratio) {
    object.scale.x *= ratio;
    object.scale.y *= ratio;
}

__forceinline void Flicker(Object& object, float size) {
    object.scale.x = object.sequence_time % 2 * 0.1f + size;
    object.scale.y = object.sequence_time % 2 * 0.1f + size;
}

__forceinline void Slow(Object& object, float step, float minimum) {
    object.parameters[1] -= step;
    if (object.parameters[1] < minimum) {
        object.parameters[1] = minimum;
    }
}

__forceinline bool StarSpark(Object& object) {
    StartMotion(object);
    Slow(object, 0.4f, 0.5f);
    Move(object);
    object.scale.y = object.scale.x *= 0.97f;
    if (!DimAlpha(object, 5)) {
        return false;
    }
    object.channels.red -= 5;
    object.channels.green -= 5;
    return true;
}

__forceinline void StarImpact(Object& object) {
    object.fighter->PlayCharacterSound(41);
    --object.lifetime;
    float spark[] = {0, 0, 0};
    for (int i = 0; i < 6; ++i) {
        spark[0] = static_cast<float>(RandomRange(360));
        spark[2] = 7;
        object.Spawn(800, object.position.x, object.position.y, object.direction, 1, spark, 3);
    }
    spark[2] = 8;
    object.Spawn(800, object.position.x, object.position.y, object.direction, 1, spark, 3);
}

__forceinline void OrbitStarImpact(Object& object) {
    float spark[] = {0, 0, 8};
    object.fighter->Spawn(800, object.position.x, object.position.y, object.direction, 1, spark, 3);
    for (int i = 0; i < 4; ++i) {
        spark[0] = static_cast<float>(RandomRange(360));
        spark[2] = 7;
        object.Spawn(800, object.position.x, object.position.y, object.direction, 1, spark, 3);
    }
}

__forceinline bool ShrinkStar(Object& object) {
    Shrink(object, 0.85f);
    if (object.channels.alpha < 10) {
        return false;
    }
    if (object.sequence_time > 10) {
        object.channels.alpha -= 10;
    }
    return true;
}

__forceinline bool HomingStar(Object& object, bool charged) {
    if (object.collision == AttackObject::kClashCanceled) {
        return false;
    }
    if (object.SpawnOnHit(0, 3, 5)) {
        return false;
    }
    object.parameters[1] += 0.5f;
    object.TurnTowardOpponent(0, 0.25f, 100);
    StartMotion(object);
    object.rotation.z += 10;
    object.scale.y = object.scale.x = Sin(static_cast<float>(object.sequence_time * 10)) * 0.5f + 1;
    if (object.sequence_time % (charged ? 4 : 7) == 0) {
        float trail[] = {object.parameters[0], 0, 2};
        object.Spawn(801, object.position.x, object.position.y, object.direction, 1, trail, 3);
    }
    if (Outside(object)) {
        return false;
    }
    object.CheckGraze(0);
    if (object.sequence_time > 180 || object.collision || object.position.y <= object.GroundHeight()) {
        object.fighter->PlayCharacterSound(3);
        --object.lifetime;
        float spark[] = {0, 0, charged ? 4.0f : 3.0f};
        object.Spawn(801, object.position.x, object.position.y, object.direction, 1, spark, 3);
        for (int i = 0; i < 12; ++i) {
            spark[0] = static_cast<float>(RandomRange(360));
            spark[1] = charged ? static_cast<float>(RandomRange(15) + 5) : RandomRange(10) + 5.0f;
            spark[2] = 5;
            object.Spawn(801, object.position.x, object.position.y, object.direction, 1, spark, 3);
        }
        spark[2] = charged ? 7.0f : 6.0f;
        object.Spawn(801, object.position.x, object.position.y, object.direction, 1, spark, 3);
    }
    Move(object);
    return true;
}

__forceinline bool HomingBurst(Object& object, bool charged) {
    object.CheckGraze(0);
    if (object.collision) {
        if (object.collision == AttackObject::kClashLost) {
            object.collision_limit = 0;
        }
        if (++object.action_data[2] > (charged ? 10 : 5)) {
            object.action_data[2] = 0;
            object.collision = AttackObject::kNoContact;
        }
    }
    Flicker(object, 1);
    if (!object.collision_limit) {
        if (!charged) {
            object.NextFrame();
            return false;
        }
        object.frame_time = 0;
        object.frame = 1;
    }
    return true;
}

__forceinline void CometImpact(Object& object) {
    --object.lifetime;
    float spark[] = {0, 0, 1};
    object.fighter->PlayCharacterSound(3);
    object.fighter->Spawn(802, object.position.x, object.position.y, object.direction, 1, spark, 3);
    for (int i = 0; i < 8; ++i) {
        spark[0] = static_cast<float>(RandomU32() % 360);
        spark[2] = 2;
        object.fighter->Spawn(802, object.position.x, object.position.y, object.direction, 1, spark, 3);
    }
    for (int j = 0; j < 8; ++j) {
        spark[0] = static_cast<float>(RandomU32() % 360);
        spark[2] = 3;
        object.fighter->Spawn(802, object.position.x, object.position.y, object.direction, 1, spark, 3);
    }
    spark[2] = 4;
    object.fighter->Spawn(802, object.position.x, object.position.y, object.direction, 1, spark, 3);
}

__forceinline void CometParticle(Object& object, float deceleration, float minimum, float scale) {
    StartMotion(object);
    Slow(object, deceleration, minimum);
    object.action_values[0] *= 0.995f;
    object.rotation.z += object.action_values[0];
    object.scale.y = object.scale.x *= scale;
}

__forceinline void CoolComet(Object& object) {
    if (object.channels.red >= 10) {
        object.channels.red -= 10;
        object.channels.green -= 10;
    }
}

__forceinline void FollowParent(Object& object) {
    object.position.x = object.linked_parent->position.x;
    object.position.y = object.linked_parent->position.y;
}

__forceinline void FollowFighter(Object& object, int x, int y) {
    object.position.x = object.fighter->position.x + object.direction * x;
    object.position.y = object.fighter->position.y + y;
}

__forceinline bool BeamOrigin(Object& object, bool skill, int offset) {
    Marisa* fighter = object.fighter;
    if (skill) {
        if ((fighter->action == 565 || fighter->action == 566) && fighter->sequence < 4) {
            FollowFighter(object, offset + 44, 85);
        } else if ((fighter->action == 567 || fighter->action == 568) && fighter->sequence < 4) {
            FollowFighter(object, offset + 48, 104);
        } else {
            return false;
        }
    } else {
        if (fighter->action == 411 && fighter->sequence < 5) {
            FollowFighter(object, 44, 85);
        } else if (fighter->action == 415 && fighter->sequence < 5) {
            FollowFighter(object, 48, 104);
        } else {
            return false;
        }
    }
    return true;
}

__forceinline void ShatterBeam(Object& object, bool check_width) {
    for (int i = 0; i < 40; ++i) {
        object.CreateEffect(201, object.position.x + object.direction * i * 30 + RandomRange(15),
                            object.position.y, object.direction, 1);
        if (check_width && object.scale.x * 256 > i * 30) {
            i = 40;
        }
    }
}

__forceinline void BeamFlash(Object& object, float sequence) {
    float args[] = {0, 0, sequence};
    object.SpawnChild(826, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline bool DimSource(Object& object) {
    object.scale.y = object.scale.x *= 0.85f;
    if (object.scale.x < 0.01f) {
        --object.lifetime;
        return false;
    }
    return true;
}

__forceinline bool SkillBeamSource(Object& object) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    if (object.SpawnOnHit(0, 0, 0)) {
        --object.lifetime;
        return false;
    }
    if (object.linked_parent) {
        FollowParent(object);
        if (object.linked_parent->action_data[0]) {
            if (!DimSource(object)) {
                return false;
            }
        } else if (object.sequence_time % 6 == 0) {
            BeamFlash(object, 3);
        }
    } else if (!DimSource(object)) {
        return false;
    }
    return true;
}

__forceinline bool FollowBeamTip(Object& object, bool inherit_layer = false) {
    if (inherit_layer) {
        object.layer = object.linked_parent->layer;
    }
    float length = object.linked_parent->action_values[1];
    object.position.x = object.linked_parent->position.x +
                        Cos(-object.linked_parent->rotation.z) * length * object.linked_parent->direction;
    object.position.y = object.linked_parent->position.y + Sin(-object.linked_parent->rotation.z) * length;
    if (object.linked_parent->action_data[0]) {
        object.scale.x = object.scale.y *= 0.8f;
        if (object.scale.y <= 0.01f) {
            --object.lifetime;
            return false;
        }
    }
    return true;
}

__forceinline bool BeamTip(Object& object, bool inherit_layer = false) {
    object.rotation.z = static_cast<float>(RandomRange(360));
    if (!object.linked_parent) {
        --object.lifetime;
        return false;
    }
    return FollowBeamTip(object, inherit_layer);
}

__forceinline void BeamBox(Object& object, int start, float angle) {
    object.SetExtraBox(start, static_cast<int>(35 * object.scale.y),
                       static_cast<int>(object.action_values[1]), static_cast<int>(-35 * object.scale.y),
                       static_cast<short>(angle), 0, 0);
}

__forceinline bool Beam(Object& object, bool skill) {
    object.action_values[0] -= 20;
    if (skill) {
        object.action_values[1] += object.parameters[1];
    } else {
        object.action_values[1] += object.action_values[2];
    }
    float& speed = skill ? object.parameters[1] : object.action_values[2];
    if (!object.action_data[0]) {
        speed += 3;
        BeamBox(object, skill ? -50 : 0, object.parameters[0]);
        object.CheckGraze(0);
        if (object.collision && ++object.action_data[1] >= 3) {
            object.collision = AttackObject::kNoContact;
            object.action_data[1] = 0;
        }
        if (object.CheckCancel(2)) {
            object.collision_limit = 0;
            object.action_data[0] = 1;
            return false;
        }
        if (object.collision_limit <= 0) {
            object.action_data[0] = 1;
            return false;
        }
        if (!BeamOrigin(object, skill, 50)) {
            object.action_data[0] = 1;
            return false;
        }
        if (object.fighter->action > 49 && object.fighter->action < 150) {
            ShatterBeam(object, true);
            --object.lifetime;
            return false;
        }
    } else {
        speed *= 0.8f;
        object.collision_limit = 0;
        object.scale.y *= 0.85f;
        if (object.scale.y <= 0.01f) {
            --object.lifetime;
            return false;
        }
    }
    return true;
}

__forceinline void AdvanceBeam(Object& object, short sequence) {
    AdvanceLifetime(object);
    if (object.sequence == sequence) {
        object.SetRect(object.action_values[0], 0, object.action_values[1], 256);
    }
}

} // namespace marisa_objects
