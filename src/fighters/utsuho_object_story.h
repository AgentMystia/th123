#pragma once

#include "fighters/utsuho_object_spells.h"

namespace utsuho_objects {

__forceinline void CurvingShot(Object& object, bool graze) {
    if (graze) {
        object.CheckGraze(0);
    }
    if (object.fighter->IsHit()) {
        object.action_data[0] = 1;
    }
    object.parameters[0] += object.parameters[3];
    object.parameters[1] += 0.5f;
    ObjectSetup::StartMotion(object);
}

__forceinline void FollowStoryShot(Object& object) {
    object.direction = object.fighter->direction;
    HoldOrb(object);
}

__forceinline bool FiringStoryShot(const Object& object) {
    return object.fighter->action == 710 &&
           (object.fighter->sequence == 3 || object.fighter->sequence == 2);
}

__forceinline bool StoryRushing(const Object& object) {
    return object.fighter->action == 720 && object.fighter->sequence == 3;
}

__forceinline bool StoryStreak(Object& object) {
    object.position.x = 0;
    object.action_values[0] += object.parameters[1];
    if (object.sequence == 6 && object.sequence_time % 60 == 0) {
        object.fighter->PlayCharacterSound(13);
    }
    if (object.sequence_time >= object.parameters[3]) {
        return Fade(object, 15);
    }
    if (object.channels.alpha <= 230) {
        object.channels.alpha += 25;
    } else {
        object.channels.alpha = 255;
    }
    return true;
}

__forceinline void OrbitAnchor(Object& object) {
    object.action_values[0] = object.fighter->position.x +
                              object.direction * object.fighter->attack_frame->effect_x;
    object.action_values[1] = object.fighter->position.y - object.fighter->attack_frame->effect_y;
}

__forceinline void OrbitLayer(Object& object) {
    if (Sin(object.parameters[0]) > 0) {
        object.layer = -1;
    } else {
        object.layer = 1;
    }
}

__forceinline void StoryOrbit(Object& object, bool reverse) {
    object.SetOrbitPosition(object.parameters[1], object.parameters[0], 0,
                            object.action_values[0], object.action_values[1], 1, 0.1f);
    object.scale.y = object.scale.x =
        Sin(reverse ? object.parameters[0] : -object.parameters[0]) * 0.25f + 1;
}

__forceinline void ExpandOrbit(Object& object, bool reverse) {
    object.action_values[2] += 1.5f;
    if (object.action_values[2] > 90) {
        object.action_values[2] = 90;
    }
    object.parameters[1] = Sin(object.action_values[2]) * 300;
    object.parameters[0] += reverse ? 0.5f : 2.0f;
    OrbitAnchor(object);
    OrbitLayer(object);
    StoryOrbit(object, reverse);
}

__forceinline void EndOrbit(Object& object, bool reverse) {
    float args[] = {static_cast<float>(object.action_data[2]), 0, 1};
    object.Spawn(920, object.position.x, object.position.y, object.direction,
                 1 - 2 * (Sin(reverse ? -object.parameters[0] : object.parameters[0]) > 0),
                 args, 3);
    args[2] = 4;
    object.Spawn(920, object.position.x, object.position.y, object.direction, -1, args, 3);
    for (float i = 0; i < 8; ++i) {
        args[0] = i * 45 + RandomRange(30);
        args[1] = RandomRange(40) * 0.1f + 12;
        args[2] = 5;
        object.Spawn(920, object.position.x, object.position.y, object.direction,
                     1 - 2 * (Sin(-args[0]) > 0), args, 3);
    }
    if (!reverse) {
        object.fighter->PlayCharacterSound(116);
    }
    --object.lifetime;
}

__forceinline bool FallingOrbit(Object& object, bool reverse) {
    object.parameters[1] += reverse ? 0.5f : object.action_values[3];
    object.action_values[1] -= 1;
    object.parameters[0] += reverse ? 1.0f : 0.5f;
    if (reverse) {
        OrbitAnchor(object);
    }
    OrbitLayer(object);
    if (object.action_values[1] <= 0) {
        EndOrbit(object, reverse);
        return false;
    }
    if (!reverse) {
        object.CheckGraze(0);
        object.CheckCancel(0);
    }
    if (std::fabs(Sin(object.parameters[0])) < (reverse ? 0.1f : 0.2f)) {
        if (!object.action_data[1]) {
            object.action_data[1] = 1;
            object.collision_limit = 1;
        }
    } else {
        object.collision_limit = 0;
        object.action_data[1] = 0;
    }
    StoryOrbit(object, false);
    return true;
}

__forceinline bool FadeOrbit(Object& object) {
    object.speed.x = 0;
    object.speed.y = 0;
    object.collision_limit = 0;
    object.scale.y = object.scale.x *= 0.97f;
    return Fade(object, 10);
}

__forceinline bool StoryFlash(Object& object) {
    object.scale.y = object.scale.x += object.parameters[1];
    object.parameters[1] -= 0.05f;
    if (object.parameters[1] <= 0.025f) {
        object.parameters[1] = 0.025f;
    }
    return FadeFlare(object, 15);
}

__forceinline bool StoryEmber(Object& object, bool growing) {
    object.rotation.z += object.action_values[0];
    object.action_values[0] *= 0.95f;
    object.parameters[1] *= 0.9f;
    if (object.parameters[1] <= 0.5f) {
        object.parameters[1] = 0.5f;
    }
    ObjectSetup::StartMotion(object);
    if (growing) {
        object.speed.y *= 0.15f;
        object.scale.y = object.scale.x += 0.01f;
    } else {
        object.scale.y = object.scale.x *= 0.98f;
    }
    if (!FadeFlare(object, 6)) {
        return false;
    }
    object.action_values[0] += 0.25f;
    object.speed.y += object.action_values[0];
    return true;
}

__forceinline void SpiralPosition(Object& object, float expansion) {
    object.parameters[1] += expansion;
    object.parameters[0] += object.parameters[3];
    object.position.x = object.action_values[0] + object.direction *
                        (Cos(-object.parameters[0]) * object.parameters[1]);
    object.position.y = object.action_values[1] +
                        Sin(-object.parameters[0]) * object.parameters[1];
}

__forceinline void StoryDustPosition(Object& object) {
    object.position.x = object.action_values[1] + object.direction *
                        (Cos(-object.parameters[0]) * object.parameters[1]);
    object.position.y = object.action_values[2] +
                        Sin(-object.parameters[0]) * object.parameters[1];
}

__forceinline bool StoryDust(Object& object) {
    if (object.fighter->IsHit()) {
        object.action_data[0] = 2;
    }
    if (object.action_data[0] == 0) {
        if (object.channels.alpha <= 240) {
            object.channels.alpha += 15;
        } else {
            object.channels.alpha = 255;
            object.action_data[0] = 1;
        }
        StoryDustPosition(object);
    }
    if (object.action_data[0] == 1) {
        ++object.action_data[1];
        StoryDustPosition(object);
        object.action_data[0] = 2;
    }
    if (object.action_data[0] == 2) {
        StoryDustPosition(object);
        return FadeEarly(object, 5);
    }
    return true;
}

__forceinline bool ChargeGlow(Object& object) {
    const float facing = object.direction;
    object.position.x = object.fighter->position.x + facing * object.parameters[0];
    object.position.y = object.fighter->position.y + object.parameters[1];
    object.scale.x += 0.001f;
    object.scale.y += 0.001f;
    if (object.channels.blue < 250) {
        object.channels.blue += 5;
    } else {
        object.channels.blue = 255;
        object.channels.green += 4;
    }
    if (object.sequence_time >= 120) {
        object.SetSequence(2);
        float args[] = {0, 0, 3};
        object.SpawnChild(989, object.position.x, object.position.y, object.direction, 1, args, 3);
        object.channels.blue = 255;
        object.channels.green = 255;
        object.channels.red = 255;
        return false;
    }
    return true;
}

__forceinline void Satellite(Object& object) {
    if (object.linked_parent) {
        object.action_values[0] = Cos(static_cast<float>(object.sequence_time)) * 80;
        object.action_values[1] += 0.5f;
        object.SetOrbitPosition(100 - object.action_values[0], object.sequence_time * 8.0f,
                                object.action_values[1], object.linked_parent->position.x,
                                object.linked_parent->position.y, 1, 0.5f);
        if (object.position.y > object.linked_parent->position.y) {
            object.layer = -1;
        } else {
            object.layer = 1;
        }
    }
    if (object.action_data[0] == 0) {
        object.sequence_time = 0;
        if (object.fighter->attack_frame->unknown_a0[0] == 0) {
            object.action_data[0] = 1;
            object.SetTrail(992, 4, 7, 1, kBlendAdd);
            object.channels.alpha = 255;
        }
    }
    if (object.action_data[0] == 1 && object.fighter->attack_frame->unknown_a0[0] == 1) {
        object.action_data[0] = 0;
        object.channels.alpha = 0;
        object.ClearTrail();
    }
}

} // namespace utsuho_objects
