#pragma once

#include "fighters/object_motion.h"
#include "fighters/object_setup.h"
#include "battle/environment.h"
#include "core/math.h"

// Yuyuko and Namazu use the same projectile families. Keep the typed
// controller and parent only in operations which read those links.
namespace butterfly_objects {

__forceinline void Drift(CharacterObjectExBase& o, float& delta) {
    o.speed.y += delta;
    delta += 0.2f;
}

__forceinline void SpinDown(CharacterObjectExBase& o, float& delta, float damping) {
    o.rotation.z += delta;
    delta *= damping;
}

__forceinline bool OutsideStage(const CharacterObjectExBase& o) {
    return o.position.x > 1380 || o.position.x < -100 ||
           o.position.y > 1060 || o.position.y < -100;
}

template <class Object>
__forceinline bool Interrupted(const Object& o) {
    return o.fighter->action > 49 && o.fighter->action < 150;
}

// The last exactly divisible step still draws once with zero opacity.
__forceinline bool Fade(CharacterObjectExBase& o, unsigned char step) {
    if (o.channels.alpha < step) {
        return false;
    }
    o.channels.alpha -= step;
    return true;
}

__forceinline void SpinDust(CharacterObjectExBase& o) {
    o.rotation.z += o.action_values[0];
    o.speed.x *= 0.97f;
    o.speed.y -= 0.15f;
}

__forceinline bool ShrinkDust(CharacterObjectExBase& o) {
    o.scale.y = o.scale.x -= 0.01f;
    return o.sequence_time < 15 || Fade(o, 10);
}

__forceinline void Scatter(CharacterObjectExBase& o, short action, int count, int offset) {
    for (int i = 0; i < count; ++i) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(50) * 0.1f + 5;
        args[2] = static_cast<float>(o.sequence + offset);
        o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

template <class Object>
__forceinline void FollowRock(Object& o) {
    o.position.x = o.linked_parent->position.x + o.direction * o.linked_parent->speed.x;
    o.position.y = o.linked_parent->position.y + o.linked_parent->speed.y;
}

template <class Object>
__forceinline void RockOverlay(Object& o) {
    FollowRock(o);
    o.scale.y = o.scale.x = Sin(o.sequence_time * 6.0f) * 0.5f + 1;
}

__forceinline void SpawnMote(CharacterObjectExBase& o, short action, float sequence, int size) {
    float args[] = {0, 0, sequence};
    o.Spawn(action, o.position.x + (RandomRange(size) - size * 0.5f),
            o.position.y + (RandomRange(size) - size * 0.5f), o.direction, -1, args, 3);
}

__forceinline void RisingMote(CharacterObjectExBase& o) {
    o.scale.y = o.scale.x *= 0.94f;
    o.speed.y -= 0.1f;
}

__forceinline void TrailPulse(CharacterObjectExBase& o) {
    if (o.sequence_time == 0) {
        o.SetTrail(990, 20, 10, 1, kBlendAdd);
    }
    o.scale.y = o.scale.x = Sin(o.sequence_time * 6.0f) * 0.1f + 0.8f;
}

template <class Object>
__forceinline void SteerShot(Object& o, float step, float limit) {
    o.speed.x += 0.3f;
    if (o.position.y > o.fighter->opponent->position.y + 100) {
        o.speed.y -= step;
        if (o.speed.y < -limit) {
            o.speed.y = -limit;
        }
    } else {
        o.speed.y += step;
        if (o.speed.y > limit) {
            o.speed.y = limit;
        }
    }
}

template <class Object>
__forceinline void HomingShot(Object& o) {
    if (o.action_data[0] <= 1) {
        o.scale.y = o.scale.x = Sin(o.sequence_time * 10.0f) * 0.1f + 0.9f;
        if (o.collision_limit == 0 || o.sequence_time >= 150 ||
            ((o.fighter->action == 411 || o.fighter->action == 415) &&
             o.fighter->sequence == 0 && o.fighter->frame == 0)) {
            o.action_data[0] = 2;
        }
    }
    o.CheckGraze(0);
    if (o.collision != Object::kNoContact) {
        ++o.action_data[1];
        if (o.action_data[1] >= 4 && o.collision_limit > 0) {
            o.action_data[1] = 0;
            o.collision = Object::kNoContact;
        }
    }
    if (o.sequence_time % 5 == 0) {
        SpawnMote(o, 801, 4, 70);
    }
    if (o.action_data[0] == 0) {
        o.parameters[1] -= 0.5f;
        if (o.parameters[1] <= 0) {
            o.parameters[1] = 0;
            o.action_data[0] = 1;
        }
    }
    if (o.action_data[0] == 1) {
        o.TurnTowardOpponent(0, 10, 100);
        o.parameters[1] += 0.05f;
        if (o.parameters[1] >= 3) {
            o.parameters[1] = 3;
        }
    }
}

template <class Object>
__forceinline void SplitRock(Object& o, short action, bool use_spawn_type = false) {
    o.fighter->PlayCharacterSound(11);
    o.action_values[1] = -Atan2(o.opponent->position.y + 100 - o.position.y,
                                o.direction * (o.opponent->position.x - o.position.x));
    const float type = use_spawn_type ? o.parameters[3] : static_cast<float>(RandomRange(4));
    for (int i = 0; i < 45; i += 15) {
        float args[] = {i + o.action_values[1] - 15, 0, type};
        o.Spawn(action, o.position.x, o.position.y, o.direction, 1, args, 3);
    }
}

template <class Object>
__forceinline void GuardPosition(Object& o, float y) {
    o.position.x = o.fighter->position.x + o.direction * 57;
    o.position.y = o.fighter->position.y + y;
}

__forceinline void DriftPuff(CharacterObjectExBase& o) {
    ObjectSetup::StartMotion(o);
    Drift(o, o.action_values[0]);
}

__forceinline void GrowRock(CharacterObjectExBase& o, float acceleration) {
    if (o.scale.x < 1) {
        o.scale.x += 0.02f;
        if (o.scale.x > 1) {
            o.scale.x = 1;
        }
        o.scale.y = o.scale.x;
    } else {
        o.scale.y = o.scale.x += 0.01f;
    }
    o.parameters[1] += acceleration;
    ObjectSetup::StartMotion(o);
    o.rotation.z = o.parameters[0];
}

} // namespace butterfly_objects
