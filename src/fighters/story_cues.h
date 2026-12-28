#pragma once

#include "battle/character.h"

// A story callback returns true to keep its cue active on the next tick.
// Immediate cues change state and return false.

namespace story {

__forceinline void PrepareOpening(CharacterEx& actor) {
    actor.action_data[0] = 640;
    actor.position.x = 100;
    actor.action_data[1] = 0;
}

__forceinline bool StandReady(CharacterEx& actor) {
    actor.position.x = 800;
    actor.direction = 1;
    actor.SetAction(Character::kStoryIdle);
    return false;
}

__forceinline bool WaitFor(const Character& actor, short action) {
    if (actor.action == action) {
        return false;
    }
    return true;
}

__forceinline void CenterCamera(bool lock) {
    g_Camera.OverrideX(lock, 640);
    g_Camera.OverrideY(lock, 0);
    g_Camera.OverrideScale(lock, 1);
}

__forceinline bool FollowFighters() {
    CenterCamera(false);
    return false;
}

__forceinline bool HoldCenter() {
    CenterCamera(true);
    return false;
}

__forceinline bool SnapToCenter() {
    CenterCamera(true);
    g_Camera.Snap();
    return false;
}

__forceinline bool Stand(Character& actor) {
    actor.position.x = 0;
    actor.position.y = 0;
    actor.Stop();
    actor.SetAction(Character::kIdle);
    return false;
}

__forceinline bool Drop(Character& actor) {
    actor.SetAction(790);
    actor.SetSequence(2);
    actor.position.x = 480;
    actor.position.y = 800;
    actor.speed.x = 0;
    actor.speed.y = 0;
    actor.gravity.y = 0.25f;
    return false;
}

__forceinline bool SpawnCue(CharacterEx& actor) {
    actor.SetAction(139);
    float parameters[3];
    parameters[0] = 0;
    parameters[1] = 0;
    parameters[2] = 0;
    actor.Spawn(999, actor.position.x, actor.position.y, 1, 1, parameters, 3);
    return false;
}

__forceinline bool Enter(Character& actor, short action) {
    actor.SetAction(action);
    actor.position.x = 70;
    actor.position.y = 240;
    actor.Stop();
    actor.speed.x = 15;
    actor.speed.y = 0;
    actor.gravity.y = 0.5f;
    return false;
}

__forceinline void Launch(Character& actor, float x, float y, float speed) {
    actor.position.x = x;
    actor.position.y = y;
    actor.direction = 1;
    actor.speed.x = speed;
    actor.speed.y = 15;
    actor.gravity.y = 0.5f;
}

__forceinline bool Weather(CharacterEx& actor, int id) {
    actor.SetWeather(id);
    actor.spawn_effect = true;
    actor.effect_delay = 0;
    actor.effect_time = 180;
    return false;
}

__forceinline bool FaceOpponent(Character& actor) {
    actor.position.y = 960;
    actor.position.x = actor.opponent->position.x + 250 * actor.opponent->direction;
    actor.direction = -actor.opponent->direction;
    actor.SetAction(795);
    return false;
}

__forceinline void SetPan(CharacterEx& actor) {
    g_Camera.OverrideX(true, 640);
    actor.OverrideCameraY(true, actor.action_data[0]);
    g_Camera.OverrideScale(true, 1);
}

__forceinline bool StartPan(CharacterEx& actor, short height = 640) {
    actor.action_data[0] = height;
    actor.action_data[1] = 0;
    SetPan(actor);
    g_Camera.Snap();
    return false;
}

__forceinline bool EnterPan(CharacterEx& actor) {
    actor.position.x = 100;
    return StartPan(actor);
}

// The descent samples the old height before subtracting five. The tick
// that first reaches zero is already the first of the sixty hold ticks.
__forceinline bool PanDown(CharacterEx& actor) {
    SetPan(actor);
    actor.action_data[0] -= 5;
    if (actor.action_data[0] <= 0) {
        actor.action_data[0] = 0;
        if (++actor.action_data[1] >= 60) {
            return false;
        }
    }
    return true;
}

__forceinline bool FloatIn(CharacterEx& actor, short action, float x) {
    actor.position.x = x;
    actor.position.y = 960;
    actor.gravity.y = 0.1f;
    actor.SetAction(action);
    return false;
}

__forceinline bool FloatOut(CharacterEx& actor) {
    actor.SetAction(796);
    actor.position.x = 100;
    actor.direction = 1;
    actor.position.y = 0;
    actor.speed.x = 7;
    actor.speed.y = 15;
    actor.gravity.y = 0.3f;
    return false;
}

__forceinline bool Appear(Character& actor, short action, float x, float y) {
    actor.position.x = x;
    actor.position.y = y;
    actor.SetAction(action);
    return false;
}

} // namespace story
