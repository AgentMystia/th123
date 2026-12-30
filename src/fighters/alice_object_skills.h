#pragma once

#include "fighters/alice_object_motion.h"

namespace alice_objects {

__forceinline void AttachLight(Object& object, short action, float sequence, char layer = 1) {
    float args[3] = {0, 0, sequence};
    object.SpawnChild(action, object.position.x, object.position.y, object.direction, layer, args, 3);
}

__forceinline void ReleaseContact(Object& object, int interval) {
    if (object.collision != AttackObject::kNoContact && ++object.action_data[0] >= interval) {
        object.action_data[0] = 0;
        object.collision = AttackObject::kNoContact;
    }
}

__forceinline bool StartingDoll(Object& object) {
    return (object.fighter->action == 500 || object.fighter->action == 501) && !object.fighter->frame;
}

__forceinline void Shine(Object& object, float limit) {
    object.scale.x += 0.1f;
    if (object.scale.x > limit) {
        object.scale.x = limit - 0.5f;
    }
    object.scale.y = object.scale.x;
    if (object.channels.alpha <= 225) {
        object.channels.alpha += 30;
    } else {
        object.channels.alpha = 255;
    }
}

__forceinline bool EndShine(Object& object) {
    if (object.channels.alpha < 20) {
        return false;
    }
    object.scale.x += 0.1f;
    object.channels.alpha -= 20;
    object.channels.red -= 20;
    object.channels.green -= 20;
    return true;
}

__forceinline bool NearOwner(Object& object) {
    return std::fabs(object.fighter->position.x - object.position.x) < 20 &&
           std::fabs(object.fighter->position.y + 100 - object.position.y) < 20;
}

__forceinline bool DollOutside(const Object& object) {
    return object.position.x > 1380 || object.position.x < -100 ||
           object.position.y > 1000 || object.position.y < -160;
}

__forceinline void DollBurst(Object& object, short action, float sequence = 2) {
    float args[3] = {0, 0, sequence};
    object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline bool SpentDoll(Object& object) {
    object.rotation.z += 15;
    if (object.channels.alpha <= 5) {
        return false;
    }
    object.channels.alpha -= 5;
    object.speed.y -= 0.5f;
    return true;
}

__forceinline bool BurstCore(Object& object) {
    object.CheckGraze(0);
    object.scale.y = object.scale.x -= 0.01f;
    if (object.channels.alpha <= 10) {
        return false;
    }
    object.channels.alpha -= 10;
    object.channels.green -= 10;
    object.channels.blue -= 10;
    return true;
}

__forceinline bool BurstRing(Object& object, float growth) {
    object.scale.y = object.scale.x += growth;
    if (object.sequence_time > 0) {
        // The small blue values wrap when the channels are decremented.
        if (object.channels.blue <= 20) {
            object.channels.green -= 20;
            object.channels.blue -= 20;
        } else {
            if (object.channels.alpha <= 20) {
                return false;
            }
            object.channels.green = 0;
            object.channels.blue = 0;
            object.channels.alpha -= 20;
        }
    }
    return true;
}

__forceinline bool BurstFlash(Object& object) {
    object.scale.y = object.scale.x += 0.1f;
    if (object.sequence_time >= 0) {
        if (object.channels.blue >= 30) {
            object.channels.green -= 30;
            object.channels.blue -= 30;
        } else {
            object.channels.green = 0;
            object.channels.blue = 0;
        }
        if (!Fade(object, 25)) {
            return false;
        }
    }
    return true;
}

__forceinline void AttachToOpponent(Object& object) {
    object.action_values[0] = object.opponent->position.x - object.position.x;
    object.action_values[1] = object.opponent->position.y - object.position.y;
    object.SetSequence(6);
    object.speed.x = 0;
    object.speed.y = 0;
}

__forceinline void BounceDoll(Object& object) {
    object.ShakeCamera(5);
    object.NextSequence();
    DollBurst(object, 816);
    object.fighter->PlayCharacterSound(6);
    object.render_mode = kGrayscale;
    object.speed.y = RandomRange(10) - object.speed.y * 0.25f;
    object.speed.x *= 0.2f;
}

__forceinline bool BurstColumn(Object& object, short action) {
    if (object.sequence_time % 2 == 0) {
        float args[3] = {0, 0, 2};
        object.Spawn(action, object.position.x, object.position.y + object.sequence_time * 50,
                     object.direction, 1, args, 3);
    }
    return object.sequence_time != 4;
}

__forceinline bool InFront(const Object& object) {
    return (object.opponent->position.x - object.position.x) * object.direction <= 200 &&
           (object.opponent->position.x - object.position.x) * object.direction >= 0;
}

__forceinline bool NearRunner(const Object& object, float horizontal) {
    return Square(object.position.x - object.opponent->position.x) <= horizontal &&
           Square(object.position.y - object.opponent->position.y) <= 10000.0f;
}

__forceinline void BurstRunner(Object& object, bool grounded) {
    object.ShakeCamera(10);
    object.SetSequence(6);
    object.render_mode = kGrayscale;
    object.shadow = false;
    DollBurst(object, 817);
    object.fighter->PlayCharacterSound(6);
    if (grounded) {
        object.position.y = object.GroundHeight();
    }
    object.speed.y = 12;
    object.speed.x = -10;
}

__forceinline void SlowDoll(Object& object) {
    object.parameters[1] -= 5;
    if (object.parameters[1] < -0.5f) {
        object.parameters[1] = -0.5f;
        object.collision_limit = 0;
    }
    StartMotion(object);
    object.CheckGraze(0);
}

__forceinline void Retreat(Object& object, int first_action = 0, int last_action = 0) {
    object.speed.x -= 2;
    if (first_action && object.collision != AttackObject::kNoContact &&
        object.fighter->action >= first_action && object.fighter->action <= last_action) {
        object.fighter->collision = object.collision;
    }
    if (object.speed.x < -0.5f) {
        object.speed.x = -0.5f;
    }
    if (object.speed.x <= 0 && object.sequence == 1) {
        object.collision_limit = 0;
        object.SetSequence(2);
    }
    Move(object);
}

// The effect visits the placed dolls in reverse order. Each visit advances
// that doll on its next update, then aims at the preceding slot or opponent.
__forceinline void VisitDoll(Object& object, int radius) {
    if (object.fighter->doll_counts[Alice::kPlaced] <= 0) {
        return;
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    if (object.fighter->doll_counts[Alice::kPlaced] > 4) {
        return;
    }
#endif
    if (Square(object.position.x - object.fighter->doll_x[object.fighter->doll_counts[Alice::kPlaced] - 1]) +
        Square(object.position.y - object.fighter->doll_y[object.fighter->doll_counts[Alice::kPlaced] - 1]) <=
        Square(radius)) {
        object.position.x = object.fighter->doll_x[object.fighter->doll_counts[Alice::kPlaced] - 1];
        object.position.y = object.fighter->doll_y[object.fighter->doll_counts[Alice::kPlaced] - 1];
        object.fighter->advance_doll[object.fighter->doll_counts[Alice::kPlaced] - 1] = true;
        if (object.fighter->doll_counts[Alice::kPlaced] == 1) {
            object.parameters[0] = -Atan2(object.opponent->position.y - object.position.y + 100,
                                          (object.opponent->position.x - object.position.x) * object.direction);
        } else {
            object.parameters[0] = -Atan2(
                object.fighter->doll_y[object.fighter->doll_counts[Alice::kPlaced] - 2] - object.position.y,
                (object.fighter->doll_x[object.fighter->doll_counts[Alice::kPlaced] - 2] -
                 object.position.x) * object.direction);
        }
        --object.fighter->doll_counts[Alice::kPlaced];
        object.collision = AttackObject::kNoContact;
        object.collision_limit = 1;
        DollBurst(object, 827);
        object.fighter->PlayCharacterSound(13);
    }
}

__forceinline bool FollowDolls(Object& object) {
    Move(object);
    if (object.fighter->doll_counts[Alice::kPlaced] <= 0 &&
        (object.position.x < -100 || object.position.x > 1380 ||
         object.position.y > 1060 || object.position.y < -260)) {
        return false;
    }
    return true;
}

__forceinline void ApproachBeamOwner(Object& object) {
    object.action_values[0] = (object.fighter->position.x + object.fighter->direction * 50 - object.position.x) * (object.fighter->position.x + object.fighter->direction * 50 - object.position.x);
    object.action_values[1] = (object.fighter->position.y + 115 - object.position.y) * (object.fighter->position.y + 115 - object.position.y);
    object.action_values[2] = sqrtf(object.action_values[0] + object.action_values[1]);
    object.parameters[0] = -Atan2(object.fighter->position.y + 115 - object.position.y,
                                  object.fighter->position.x + object.fighter->direction * 50 - object.position.x);
    object.parameters[1] = object.action_values[2] * 0.2f;
    if (object.parameters[1] > 50) {
        object.parameters[1] = 50;
    }
    StartMotion(object);
    if (object.speed.x < 0) {
        object.direction = -1;
    } else {
        object.direction = 1;
    }
}

__forceinline void ApproachBeamPosition(Object& object, float x, float y) {
    object.action_values[0] = (x - object.position.x) * (x - object.position.x);
    object.action_values[1] = (y - object.position.y) * (y - object.position.y);
    object.action_values[2] = sqrtf(object.action_values[0] + object.action_values[1]);
    object.parameters[0] = -Atan2(y - object.position.y, x - object.position.x);
    object.parameters[1] = object.action_values[2] * 0.2f;
    if (object.parameters[1] > 50) {
        object.parameters[1] = 50;
    }
    StartMotion(object);
    if (object.speed.x < 0) {
        object.direction = -1;
    } else {
        object.direction = 1;
    }
}

__forceinline void FireBeam(Object& object, short action, int sound = 9) {
    float args[3] = {0, 0, 5};
    object.SpawnChild(action, object.position.x + object.direction * 60, object.position.y + 5,
                      object.direction, 1, args, 3);
    object.fighter->PlayCharacterSound(sound);
}

__forceinline bool BeamEnded(const Object& object, bool orbit) {
    if (orbit) {
        return (object.fighter->action != 566 && object.fighter->action != 569) ||
               ((object.fighter->action == 566 || object.fighter->action == 569) &&
                object.fighter->sequence >= 3);
    }
    int duration = 15;
    if (object.fighter->skill_levels[7] >= 2) {
        duration = 20;
    }
    if (object.fighter->skill_levels[7] >= 3) {
        duration = 25;
    }
    if (object.fighter->skill_levels[7] >= 4) {
        duration = 30;
    }
    return object.sequence_time >= duration ||
           (object.fighter->action != 565 && object.fighter->action != 567) ||
           ((object.fighter->action == 565 || object.fighter->action == 567) && object.fighter->sequence >= 3);
}

__forceinline void EndBeam(Object& object) {
    object.action_values[0] = 0;
    object.action_values[1] = 0;
    object.action_values[2] = 0;
    object.NextSequence();
}

__forceinline void FollowEmitter(Object& object) {
    if (object.linked_parent) {
        object.position.x = object.linked_parent->position.x + object.direction * 60;
        object.position.y = object.linked_parent->position.y + 5;
    }
    object.scale.y = object.scale.x = (object.sequence_time & 2) * 0.2f + 1;
}

__forceinline bool BeamFlash(Object& object, bool orbit) {
    if (!object.action_data[0]) {
        if (object.sequence_time < 40) {
            FollowEmitter(object);
        } else {
            object.action_data[0] = 1;
        }
        if (Hit(object)) {
            return false;
        }
        if (BeamEnded(object, orbit)) {
            object.action_data[0] = 1;
        }
    }
    if (object.action_data[0] == 1) {
        object.scale.y = object.scale.x *= 0.85f;
        if (object.scale.x < 0.02f) {
            return false;
        }
    }
    return true;
}

__forceinline void ScatterBeam(Object& object, int count, int spacing, int jitter) {
    for (int i = 0; i < count; ++i) {
        object.CreateEffect(201, object.position.x + object.direction * i * spacing + RandomRange(jitter),
                            object.position.y + 10 - RandomRange(20), object.direction, 1);
    }
}

__forceinline void BeamContact(Object& object) {
    if (object.linked_parent) {
        FollowParent(object);
        if (object.linked_parent->action_data[0] == 1) {
            object.action_data[0] = 2;
        }
    }
    object.CheckGraze(0);
    if (object.collision != AttackObject::kNoContact && ++object.action_data[1] >= 3) {
        object.action_data[1] = 0;
        object.collision = AttackObject::kNoContact;
    }
}

__forceinline bool FadeBeam(Object& object) {
    if (object.action_data[0] == 2) {
        object.collision_limit = 0;
        object.scale.y *= 0.85f;
        if (object.scale.y <= 0.01f) {
            return false;
        }
    }
    return true;
}

} // namespace alice_objects
