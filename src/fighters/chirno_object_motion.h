#pragma once

#include "fighters/chirno.h"
#include "fighters/object_motion.h"
#include "fighters/object_setup.h"
#include "battle/environment.h"
#include "core/math.h"
#include <math.h>

namespace chirno_objects {

typedef ChirnoObject Object;
using ObjectMotion::AdvanceLifetime;
using ObjectMotion::Move;
using ObjectMotion::Retire;
using ObjectSetup::StartMotion;

__forceinline bool Fade(Object& object, int step) {
    if (object.channels.alpha < step) {
        return false;
    }
    object.channels.alpha -= step;
    return true;
}

__forceinline void Grow(Object& object, float step) {
    object.scale.y = object.scale.x += step;
}

__forceinline bool OutsideStage(const Object& object) {
    return object.position.x > 1380 || object.position.x < -100 ||
           object.position.y > 1000 || object.position.y < -100;
}

__forceinline bool EnteredSequence(const Object& object, short sequence) {
    return !object.sequence_time && !object.frame_time && !object.frame &&
           object.sequence == sequence;
}

__forceinline bool EnteredFrame(const Object& object, short frame) {
    return !object.frame_time && object.frame == frame;
}

// Flakes slow along the initial heading. A separate vertical offset makes
// the larger pieces fall faster as they lose their initial momentum.
__forceinline bool Drift(Object& object, bool shallow = false, float fall = 0.05f,
                         float scale = 1.005f, int fade = 5) {
    object.rotation.z += object.action_values[0];
    object.action_values[0] *= 0.95f;
    object.scale.y = object.scale.x *= scale;
    StartMotion(object);
    if (shallow) {
        object.speed.y *= 0.25f;
    }
    object.parameters[1] *= 0.95f;
    object.speed.y += object.action_values[1];
    object.action_values[1] -= fall;
    if (object.action_values[1] <= -5) {
        object.action_values[1] = -5;
    }
    return Fade(object, fade);
}

__forceinline bool Shrink(Object& object, bool fine) {
    object.rotation.z += object.action_values[0];
    object.action_values[0] *= 0.95f;
    object.scale.y = object.scale.x *= 0.98f;
    StartMotion(object);
    object.parameters[1] *= fine ? 0.9f : 0.95f;
    if (!fine) {
        object.action_values[1] -= 0.1f;
    }
    return Fade(object, 10);
}

__forceinline bool Bounce(Object& object) {
    object.rotation.z += object.action_values[0];
    object.speed.y -= 0.5f;
    if (object.speed.y < 0 && object.position.y <= object.GroundHeight()) {
        object.speed.y *= -0.75f;
        object.speed.x *= 0.5f;
    }
    return object.sequence_time < object.action_data[0] || Fade(object, 10);
}

__forceinline void Fragments(Object& object, short action, float* args, int count, float sequence) {
    args[2] = sequence;
    for (int i = 0; i < count; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = static_cast<float>(RandomRange(10));
        object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void Shatter(Object& object, short action) {
    object.fighter->PlayCharacterSound(1);
    Retire(object);
    float args[3] = {0, 0, 4};
    Fragments(object, action, args, 2, 4);
    Fragments(object, action, args, 3, 5);
    Fragments(object, action, args, 3, 6);
}

__forceinline void GrowCrystal(Object& object) {
    object.scale.x += 0.2f;
    if (object.scale.x >= object.action_values[1]) {
        object.scale.x = object.action_values[1];
    }
    object.scale.y = object.scale.x;
}

__forceinline void CrystalTrail(Object& object, short action, int spread = 60) {
    float args[3] = {0, 0, 1};
    if (RandomRange(100) <= 50) {
        args[2] = 2;
    }
    object.Spawn(action, object.position.x + RandomRange(spread) - spread * 0.5f,
                 object.position.y + RandomRange(spread) - spread * 0.5f,
                 object.direction, 1, args, 3);
}

__forceinline void Flake(Object& object, short action, int speeds, float base, float sequence) {
    float args[3] = {static_cast<float>(RandomRange(360)),
                     RandomRange(speeds) * 0.1f + base, sequence};
    object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline bool SmallBounce(Object& object) {
    object.rotation.z += object.action_values[0];
    object.speed.y -= 0.2f;
    if (object.speed.y < 0 && object.position.y <= object.GroundHeight()) {
        object.speed.y *= -0.75f;
        object.speed.x *= 0.5f;
    }
    return object.sequence_time < 0 || Fade(object, 15);
}

__forceinline void Burst(Object& object, float* args, short action, int count, int speeds,
                         float base, float sequence) {
    for (int i = 0; i < count; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(speeds) + base;
        args[2] = sequence;
        object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void Hand(Object& object, Chirno* const& player) {
    object.position.x = player->position.x + object.direction * player->attack_frame->effect_x;
    object.position.y = player->position.y - player->attack_frame->effect_y;
}

__forceinline void SpellHand(Object& object, Chirno* const& player) {
    object.position.x = player->position.x + player->direction * player->attack_frame->effect_x;
    object.position.y = player->position.y - player->attack_frame->effect_y;
}

__forceinline void FollowHand(Object& object, Chirno* player) {
    object.scale.x += 0.05f;
    object.scale.y += 0.05f;
    Hand(object, player);
}

__forceinline bool FadeThrough(Object& object, int step) {
    if (object.channels.alpha <= step) {
        return false;
    }
    object.channels.alpha -= step;
    return true;
}

__forceinline bool FallingIce(Object& object) {
    object.rotation.z += object.action_values[0];
    object.speed.y -= 0.1f;
    object.scale.y = object.scale.x *= 0.98f;
    return Fade(object, 15);
}

__forceinline bool IceShard(Object& object, float gravity = 0.2f) {
    object.speed.y -= gravity;
    object.rotation.z += object.action_values[0];
    if (!FadeThrough(object, 10)) {
        return false;
    }
    if (object.speed.y < 0 && object.position.y <= object.GroundHeight()) {
        object.speed.y *= -0.75f;
        object.speed.x *= 0.5f;
    }
    return true;
}

__forceinline void Hover(Object& object, Chirno* player, float height, float growth = 0.01f) {
    object.position.x = player->position.x;
    object.position.y = player->position.y + height;
    object.scale.y = object.scale.x =
        object.action_values[0] + Sin(object.sequence_time * 2.0f) * 0.25f;
    object.action_values[0] += growth;
}

__forceinline void SnowballBox(Object& object) {
    const int low = static_cast<int>(object.scale.x * -50);
    const int high = static_cast<int>(object.scale.x * 50);
    object.SetExtraBox(low, high, high, low, static_cast<short>(object.parameters[0]), 0, 0);
}

__forceinline void SnowballTrail(Object& object, short action, float* args) {
    args[0] = -static_cast<float>(RandomRange(360));
    args[1] = RandomRange(5) + 5.0f;
    args[2] = 2;
    object.Spawn(action, object.position.x + Cos(-args[0]) * 50 * object.direction,
                 object.position.y + Sin(-args[0]) * 50, object.direction, 1, args, 3);
}

__forceinline void BreakSnowball(Object& object, float& flake, short action, float* args, bool high,
                                int pieces = 12, float flakes = 8, float step = 45) {
    for (int i = 0; i < pieces; ++i) {
        args[0] = -static_cast<float>(RandomRange(360));
        args[1] = RandomRange(7) + (high ? 8.0f : 3.0f);
        args[2] = 8.0f + (RandomRange(10) > 5);
        object.Spawn(action,
                     object.position.x + args[1] * 5 * object.scale.x *
                         Cos(-args[0]) * object.direction,
                     high ? object.position.y + args[1] * 5 * object.scale.y * Sin(-args[0]) + 100 :
                            object.position.y + args[1] * 5 * object.scale.y * Sin(-args[0]),
                     object.direction, 1, args, 3);
    }
    for (flake = 0; flake < flakes; ++flake) {
        args[0] = flake * step - RandomRange(30);
        args[1] = RandomRange(2) + (high ? 13.0f : pieces == 3 ? 3.0f : 8.0f);
        args[2] = 2;
        object.Spawn(action, object.position.x + Cos(-args[0]) * 50 * object.direction,
                     high ? object.position.y + Sin(-args[0]) * 50 + 100 :
                            object.position.y + Sin(-args[0]) * 50,
                     object.direction, 1, args, 3);
    }
}

__forceinline void ScatterIce(Object& object, short action, int count, bool sound = true) {
    if (sound) {
        object.fighter->PlayCharacterSound(1);
    }
    for (int i = 0; i < count; ++i) {
        float args[3] = {-static_cast<float>(RandomRange(180)), RandomRange(5) + 5.0f,
                         8.0f + (RandomRange(10) > 5)};
        object.Spawn(action, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void FrozenGround(Object& object) {
    // Only the first child reads a fourth argument. This landing path in
    // the original passes three, unlike Chirno's direct trap placement.
#ifdef TH123_MATCH_RETAIL_LAYOUT
    float args[3] = {0, 0, 10};
    object.Spawn(811, object.position.x, object.GroundHeight(), object.direction, 1, args, 3);
#else
    float args[4] = {0, 0, 10, 0};
    object.Spawn(811, object.position.x, object.GroundHeight(), object.direction, 1, args, 4);
#endif
    args[2] = 4;
    object.Spawn(811, object.position.x, object.GroundHeight(), object.direction, 1, args, 3);
    for (float i = 0; i < 8; ++i) {
        args[0] = i * 45 + RandomRange(30);
        args[1] = 15;
        args[2] = 2;
        object.Spawn(811, object.position.x, object.GroundHeight(), object.direction, 1, args, 3);
    }
    for (int i = 0; i < 15; ++i) {
        args[0] = static_cast<float>(RandomRange(180));
        args[1] = RandomRange(15) + 5.0f;
        args[2] = 3;
        object.Spawn(811, object.position.x, object.GroundHeight(), object.direction, 1, args, 3);
    }
}

__forceinline void RingFlake(Object& object, float* args, char layer, short action) {
    object.Spawn(action, object.position.x + Cos(-args[0]) * 150 * object.direction,
                 object.position.y + Sin(-args[0]) * 25, object.direction, layer, args, 3);
}

__forceinline void TrapRing(Object& object, short action = 811) {
    float args[3] = {object.sequence_time * 4.0f, 3, 2};
    if (Sin(object.sequence_time * 4.0f) > 0) {
        RingFlake(object, args, -1, action);
        args[0] += 180;
        RingFlake(object, args, 1, action);
    } else {
        RingFlake(object, args, 1, action);
        args[0] += 180;
        RingFlake(object, args, -1, action);
    }
}

} // namespace chirno_objects
