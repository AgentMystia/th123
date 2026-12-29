#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/iku.h"
#include "fighters/object_motion.h"
#include "fighters/object_setup.h"

namespace iku_objects {

typedef IkuObject Object;

using ObjectMotion::AdvanceLifetime;
using ObjectMotion::Move;

__forceinline bool Entered(const Object& object, short sequence) {
    return !object.sequence_time && !object.frame_time && !object.frame &&
           object.sequence == sequence;
}

__forceinline void FinishAt(Object& object, short sequence) {
    AdvanceLifetime(object);
    if (Entered(object, sequence)) {
        --object.lifetime;
    }
}

__forceinline bool Outside(const Object& object, int margin = 100) {
    return object.position.x > kStageWidth + margin || object.position.x < -margin ||
           object.position.y > 960 + margin || object.position.y < -margin;
}

// Use the strict threshold here. LoseAlpha also draws the tick at alpha zero.
__forceinline bool Fade(Object& object, unsigned char amount) {
    if (object.channels.alpha <= amount) {
        --object.lifetime;
        return false;
    }
    object.channels.alpha -= amount;
    return true;
}

__forceinline void ContactSpark(Object& object) {
    float spark[3];
    spark[0] = static_cast<float>(RandomRange(360));
    spark[1] = 0;
    spark[2] = 2;
    object.Spawn(801, object.position.x, object.position.y, object.direction, 1, spark, 3);
    object.collision = AttackObject::kNoContact;
}

// The trail outlives its emitter. Fade the sampled strip while the sprite stays hidden.
__forceinline bool FadeTrail(Object& object) {
    object.channels.alpha = 0;
    object.action_data[0] -= 5;
    if (object.action_data[0] <= 0) {
        object.action_data[0] = 0;
        --object.lifetime;
        return false;
    }
    object.SetTrailSampling(false, 1);
    object.SetTrailAlpha(static_cast<unsigned char>(object.action_data[0]));
    return true;
}

__forceinline void GroundSpray(Object& object, short id, float type) {
    for (int angle = 0; angle < 360; angle += 60) {
        float spark[3];
        spark[0] = angle + 30.0f + RandomRange(30);
        spark[1] = 20;
        spark[2] = type;
        if (spark[0] >= 0 && spark[0] <= 180) {
            object.Spawn(id, object.position.x, object.GroundHeight(), object.direction, 1, spark, 3);
        } else {
            object.Spawn(id, object.position.x, object.GroundHeight(), object.direction, -1, spark, 3);
        }
    }
}

__forceinline bool DriftingSpark(Object& object) {
    ObjectSetup::StartMotion(object);
    object.parameters[1] *= 0.9f;
    if (object.parameters[1] < 0.5f) {
        object.parameters[1] = 0.5f;
    }
    object.rotation.z += object.action_values[1];
    object.scale.y = object.scale.x += 0.02f;
    return object.sequence_time < 0 || Fade(object, 5);
}

// The bolt loses green and red on the last tick even when alpha reaches zero.
__forceinline bool DimBolt(Object& object, unsigned char amount) {
    if (object.channels.alpha >= amount) {
        object.channels.alpha -= amount;
        object.channels.green -= amount;
        object.channels.red -= amount;
    } else {
        --object.lifetime;
        return false;
    }
    return true;
}

// The three blue fades change the same channels. Preserve the original store order
// for sparks, columns and arcs. The caller checks the alpha threshold first.
__forceinline void DimSpark(Object& object, unsigned char amount) {
    object.channels.alpha -= amount;
    object.channels.red -= amount;
    object.channels.green -= amount;
}

__forceinline void DimColumn(Object& object, unsigned char amount) {
    object.channels.red -= amount;
    object.channels.green -= amount;
    object.channels.alpha -= amount;
}

__forceinline void DarkenArc(Object& object, unsigned char amount) {
    object.channels.alpha -= amount;
    object.channels.green -= amount;
    object.channels.red -= amount;
}

__forceinline bool LoseAlpha(Object& object, int amount) {
    if (object.channels.alpha < amount) {
        --object.lifetime;
        return false;
    }
    object.channels.alpha -= amount;
    return true;
}

__forceinline bool FadeColumn(Object& object) {
    if (object.channels.alpha < 15) {
        --object.lifetime;
        return false;
    }
    object.channels.red -= 15;
    object.channels.green -= 15;
    object.channels.alpha -= 15;
    return true;
}

// A contact stays latched until the interval expires, even after leaving the target.
__forceinline void RepeatContact(Object& object, int interval) {
    if (object.collision && object.collision_limit > 0 && ++object.action_data[0] >= interval) {
        object.action_data[0] = 0;
        object.collision = AttackObject::kNoContact;
    }
}

__forceinline void FollowColumn(Object& object) {
    object.action_values[0] -= 120;
    if (object.action_values[0] < 0) {
        object.action_values[0] = 0;
    }
    object.position.y = object.fighter->position.y + 320 + object.action_values[0];
    object.position.x = object.fighter->position.x;
    object.CheckGraze(0);
}

// Use the skill-specific follow point and contact interval.
__forceinline bool TrackArc(Object& object, short action, short first, int height) {
    if (object.SpawnOnHit(0, 3, 5)) {
        --object.lifetime;
        return false;
    }
    if (object.fighter->action != action) {
        --object.lifetime;
        return false;
    }
    // Sequences 1 and 4 test the same owner sequence at both thresholds.
    if ((object.fighter->sequence == first && object.fighter->frame >= 13) ||
        (object.fighter->sequence == 1 && object.fighter->frame >= 7)) {
        object.action_data[1] = 1;
        object.collision_limit = 0;
    } else {
        object.FollowSource(150, height);
        object.CheckGraze(0);
        if (object.collision) {
            ++object.action_data[0];
            if (object.action_data[0] >= 6 ||
                (action == 505 && object.action_data[0] >= 5 &&
                     object.fighter->skill_levels[4] >= 3)) {
                object.collision = AttackObject::kNoContact;
                object.action_data[0] = 0;
            }
        }
    }
    return true;
}

__forceinline float ArcDuration(const Object& object) {
    float duration;
    if (!object.sequence) {
        duration = 90;
        if (object.fighter->skill_levels[5] >= 2) {
            duration = 120;
        }
        if (object.fighter->skill_levels[5] >= 3) {
            duration = 150;
        }
        if (object.fighter->skill_levels[5] >= 4) {
            duration = 180;
        }
    } else {
        duration = 45;
        if (object.fighter->skill_levels[5] >= 2) {
            duration = 60;
        }
        if (object.fighter->skill_levels[5] >= 3) {
            duration = 75;
        }
        if (object.fighter->skill_levels[5] >= 4) {
            duration = 90;
        }
    }
    return duration;
}

__forceinline void ArcSpray(Object& object) {
    for (int angle = 0; angle < 360; angle += 60) {
        float spark[3];
        spark[0] = angle + 30.0f + RandomRange(30);
        spark[1] = 20;
        spark[2] = 2;
        if (spark[0] >= 0 && spark[0] <= 180) {
            object.Spawn(816, object.position.x, object.position.y, object.direction, 1, spark, 3);
        } else {
            object.Spawn(816, object.position.x, object.position.y, object.direction, -1, spark, 3);
        }
    }
}

__forceinline bool CoolDischarge(Object& object) {
    if (object.channels.green >= 10) {
        object.channels.green -= 10;
        object.channels.red -= 10;
    } else {
        object.channels.green = 0;
        object.channels.red = 0;
        if (!LoseAlpha(object, 10)) {
            return false;
        }
    }
    return true;
}

__forceinline void SparkTrail(Object& object, short id = 813) {
    if (object.sequence_time % 5 == 0) {
        float spark[3];
        spark[0] = object.parameters[0];
        spark[1] = 0;
        spark[2] = 2;
        object.Spawn(id, object.position.x, object.position.y, object.direction, 1, spark, 3);
    }
}

__forceinline void ScatterSpark(Object& object, short id = 813) {
    float spark[3];
    spark[0] = static_cast<float>(RandomRange(360));
    spark[1] = RandomRange(10) + 2.0f;
    spark[2] = 4;
    object.Spawn(id, object.position.x, object.position.y, object.direction, 1, spark, 3);
}

__forceinline bool ChargeDischarge(Object& object, bool flicker) {
    if (object.SpawnOnHit(0, 3, 5)) {
        --object.lifetime;
        return false;
    }
    const Iku& owner = *object.fighter;
    if (owner.action == 560 || owner.action == 561 || owner.action == 562 || owner.action == 563) {
        if (!owner.sequence && !owner.frame) {
            object.action_data[0] = 1;
        }
    } else {
        object.action_data[0] = 1;
    }
    object.CheckGraze(0);
    object.CheckCancel(3);
    SparkTrail(object);
    if (flicker && RandomRange(100) <= 10) {
        float flash[3];
        flash[0] = 0;
        flash[1] = 0;
        flash[2] = 7;
        object.Spawn(813, object.position.x, object.position.y, object.direction, 1, flash, 3);
    }
    if (object.sequence_time % 2 == 0) {
        ScatterSpark(object);
    }
    return true;
}

__forceinline void AimDischarge(Object& object) {
    object.parameters[0] = -Atan2(
        object.opponent->position.y + 100 - object.position.y,
        (object.opponent->position.x - object.position.x) * object.direction);
    object.collision_limit = 1;
    float spark[3];
    spark[0] = static_cast<float>(RandomRange(360));
    spark[1] = 0;
    spark[2] = 1;
    object.Spawn(813, object.position.x, object.position.y, object.direction, 1, spark, 3);
    if (object.fighter->skill_levels[3] >= 4) {
        spark[0] = object.parameters[0] + 20;
        spark[1] = object.parameters[1];
        spark[2] = 5;
        object.Spawn(813, object.position.x, object.position.y, object.direction, 1, spark, 3);
        spark[0] = object.parameters[0] - 20;
        spark[1] = object.parameters[1];
        spark[2] = 5;
        object.Spawn(813, object.position.x, object.position.y, object.direction, 1, spark, 3);
    }
}

// The veil uses the same green and red decay as the falling bolt.
__forceinline bool DimLightning(Object& object, unsigned char step) {
    if (!LoseAlpha(object, step)) {
        return false;
    }
    object.channels.green -= step;
    object.channels.red -= step;
    return true;
}

__forceinline void DecayBolt(Object& object, float factor) {
    object.action_values[0] *= factor;
    if (object.action_values[0] <= 0.05f) {
        object.action_values[0] = 0.05f;
    }
}

__forceinline bool Released(const Object& object) {
    return (!object.fighter->input.buttons[1] && object.parameters[1] == 0) ||
           (!object.fighter->input.buttons[2] && object.parameters[1] == 1);
}

__forceinline void Strike(Object& object) {
    float bolt[3];
    bolt[0] = 0;
    bolt[1] = 0;
    bolt[2] = 6;
    if (object.parameters[1] == 0) {
        object.Spawn(817, object.opponent->position.x, 640, object.direction, 1, bolt, 3);
    } else {
        object.Spawn(817, object.fighter->position.x, 640, object.direction, 1, bolt, 3);
    }
    --object.lifetime;
}

__forceinline void TouchDown(Object& object) {
    --object.lifetime;
    float bolt[3];
    bolt[0] = 0;
    bolt[1] = 0;
    bolt[2] = 2;
    if (object.fighter->skill_levels[6] >= 4) {
        bolt[2] = 1;
    }
    object.Spawn(817, object.position.x, 0, object.direction, 1, bolt, 3);
    bolt[2] = 3;
    object.Spawn(817, object.position.x, 0, object.direction, -1, bolt, 3);
    bolt[2] = 7;
    object.Spawn(817, object.position.x, 0, object.direction, 1, bolt, 3);

    for (int i = 0; i < 360; i += 45) {
        bolt[0] = i + 22.5f + object.action_values[0];
        bolt[1] = 30;
        bolt[2] = 4;
        if (bolt[0] >= 0 && bolt[0] <= 180) {
            object.Spawn(817, object.position.x, object.position.y, object.direction, 1, bolt, 3);
        } else {
            object.Spawn(817, object.position.x, object.position.y, object.direction, -1, bolt, 3);
        }
    }
    object.fighter->PlayCharacterSound(13);
}

__forceinline void ApproachFloor(Object& object) {
    object.position.y *= 0.85f;
    object.scale.x *= 0.99f;
    object.scale.y *= 0.95f;
}

// At higher levels the angle snaps inside the threshold when crossed.
__forceinline void AimBolt(Object& object) {
    object.TurnTowardOpponent(0, 360, 100);
    if (object.fighter->skill_levels[7] <= 1) {
        if (object.parameters[0] > 30) {
            object.parameters[0] = 30;
        }
        if (object.parameters[0] < -30) {
            object.parameters[0] = -30;
        }
    } else if (object.fighter->skill_levels[7] <= 3) {
        if (object.parameters[0] > 45) {
            object.parameters[0] = 35;
        }
        if (object.parameters[0] < -45) {
            object.parameters[0] = -35;
        }
    } else {
        if (object.parameters[0] > 60) {
            object.parameters[0] = 40;
        }
        if (object.parameters[0] < -60) {
            object.parameters[0] = -40;
        }
    }
    object.parameters[1] = 25;
    if (object.fighter->skill_levels[7] >= 2) {
        object.parameters[1] = 27.5f;
    }
    if (object.fighter->skill_levels[7] >= 4) {
        object.parameters[1] = 30;
    }
    ObjectSetup::StartMotion(object);
    object.collision_limit = 1;
}

__forceinline void RotateRing(Object& object) {
    if (object.sequence_time % 4 == 0) {
        object.rotation.z = static_cast<float>(RandomRange(360));
    }
}

__forceinline void FollowEffectPoint(Object& object) {
    object.position.x = object.direction * object.fighter->attack_frame->effect_x +
                        object.fighter->position.x;
    object.position.y = object.fighter->position.y - object.fighter->attack_frame->effect_y;
}

__forceinline bool HoldingBeam(const Object& object) {
    return object.fighter->action >= 550 && object.fighter->action <= 554 &&
           object.fighter->sequence == 1;
}

// Changing tilt direction restarts the twenty-tick delay. The second beam
// inherits its parent's angle and keeps the offset supplied on creation.
__forceinline void TiltBeam(Object& object) {
    if (!object.linked_parent) {
        FollowEffectPoint(object);
        if (object.fighter->input.vertical < 0) {
            if (object.action_data[1] > 0) {
                object.action_data[1] = 0;
            }
            --object.action_data[1];
        }
        if (object.fighter->input.vertical > 0) {
            if (object.action_data[1] < 0) {
                object.action_data[1] = 0;
            }
            ++object.action_data[1];
        }
        if (object.action_data[1] >= 20) {
            object.action_data[1] = 0;
            object.parameters[0] += 15;
        }
        if (object.action_data[1] <= -20) {
            object.action_data[1] = 0;
            object.parameters[0] -= 15;
        }
    } else {
        object.parameters[0] = object.linked_parent->parameters[0] + object.parameters[3];
        object.position.x = object.linked_parent->position.x;
        object.position.y = object.linked_parent->position.y;
    }
    object.SetExtraBox(0, static_cast<int>(15 * object.scale.y),
                       1680, static_cast<int>(-15 * object.scale.y),
                       static_cast<short>(object.parameters[0]), 0, 0);
    object.CheckGraze(0);
    if (object.collision) {
        if (++object.action_data[2] >= 15) {
            object.collision = AttackObject::kNoContact;
            object.action_data[2] = 0;
        }
    } else {
        object.action_data[2] = 0;
    }
}

__forceinline bool PairContact(Object& object) {
    if (object.SpawnOnHit(0, 0, 0)) {
        object.collision_limit = 0;
    }
    if (object.CheckGraze(10) || object.sequence_time >= 360 ||
        ((object.fighter->action == 570 || object.fighter->action == 571 ||
          object.fighter->action == 572 || object.fighter->action == 573) &&
         !object.fighter->frame && !object.fighter->sequence)) {
        object.collision_limit = 0;
    }
    if (object.collision) {
        int limit = 1;
        if (object.fighter->skill_levels[11] >= 2) {
            limit = 2;
        }
        if (object.fighter->skill_levels[11] >= 4) {
            limit = 3;
        }
        object.CheckCancel(limit);
        if (object.action_data[0] <= 10) {
            ++object.action_data[0];
            return false;
        }
        if (object.collision_limit > 0 && ++object.action_data[0] >= 20) {
            object.action_data[0] = 0;
            object.collision = AttackObject::kNoContact;
        }
    }
    return true;
}

// Mirror the two ends of the beam with the signs in the second parameter.
__forceinline void PairOrbit(Object& object, short action) {
    if (object.sequence_time % 60 == 0) {
        float ring[3] = {0, 0, 1};
        object.SpawnChild(action, object.position.x, object.position.y, object.direction, 1, ring, 3);
    }
    object.position.x = Cos(-object.linked_parent->rotation.z) * 50 *
                        object.linked_parent->scale.x * object.direction * object.parameters[1] +
                        object.linked_parent->position.x;
    object.position.y = Sin(-object.linked_parent->rotation.z) * 50 *
                        object.linked_parent->scale.x * object.parameters[1] +
                        object.linked_parent->position.y;
}

} // namespace iku_objects
