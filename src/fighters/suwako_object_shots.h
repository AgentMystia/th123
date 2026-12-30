#pragma once

#include "fighters/suwako_object_motion.h"

namespace suwako_objects {

__forceinline void SplitDroplet(Object& object) {
    float args[3] = {0, 6, 2};
    object.Spawn(800, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 1;
    for (int i = 0; i < 3; ++i) {
        args[0] = -100.0f - RandomRange(160);
        object.Spawn(800, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void BounceStone(Object& object, short wallAction = 801, short groundAction = 801) {
    if (object.position.y - 63 <= object.GroundHeight() && object.speed.y < 0) {
        object.fighter->PlayCharacterSound(2);
        object.speed.y *= -1;
        --object.parameters[3];
        float args[3] = {0, 0, 2};
        object.Spawn(groundAction, object.position.x, object.GroundHeight(), object.direction, -1, args, 3);
    }
    if ((object.speed.x * object.direction > 0 && object.position.x + 63 >= g_Camera.right) ||
        (object.speed.x * object.direction < 0 && object.position.x - 63 <= g_Camera.left)) {
        object.fighter->PlayCharacterSound(2);
        object.speed.x *= -1;
        --object.parameters[3];
        float args[3] = {90, 0, 2};
        if (object.speed.x > 0) {
            object.Spawn(wallAction, object.position.x + object.direction * 63, object.position.y,
                         object.direction, -1, args, 3);
        }
        if (object.speed.x < 0) {
            object.Spawn(wallAction, object.position.x - object.direction * 63, object.position.y,
                         object.direction, -1, args, 3);
        }
    }
}

__forceinline void SurfaceSpray(Object& object) {
    float args[3];
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = RandomRange(20) + 10.0f;
    args[2] = 2;
    object.Spawn(989, object.position.x, object.position.y, object.direction, 1 - 2 * (Sin(args[0]) > 0), args,
                 3);
    for (float i = 0; i < 2; ++i) {
        args[0] = -30.0f - RandomRange(60);
        args[1] = RandomRange(10) + 5.0f;
        args[2] = 3.0f + (RandomRange(10) > 5);
        object.Spawn(989, object.position.x + object.direction * (RandomRange(100) - 50.0f), object.position.y,
                     object.direction, 1, args, 3);
    }
}

__forceinline void BreakSurface(Object& object) {
    object.fighter->PlayCharacterSound(3);
    object.fighter->ShakeCamera(5);
    float args[3] = {0, 0, 2};
    if (object.parameters[3] >= 1) {
        args[2] = 3;
    }
    object.Spawn(805, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[2] = 4;
    object.Spawn(811, object.position.x, object.position.y, object.direction, -1, args, 3);
    for (int i = 0; i < 10; ++i) {
        args[0] = -45.0f - RandomRange(90);
        args[1] = RandomRange(20) + 10.0f;
        args[2] = 2;
        object.Spawn(811, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void ScatterOrbit(Object& object) {
    for (int i = 0; i < 4; ++i) {
        float args[3] = {static_cast<float>(RandomRange(360)), RandomRange(4) + 3.0f,
                         2.0f + (RandomRange(100) >= 50)};
        object.Spawn(806, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void SplitSplash(Object& object) {
    float args[3] = {-10.0f - RandomRange(160), RandomRange(6) + 10.0f, 1};
    object.Spawn(808, object.position.x, object.position.y, object.direction, 1, args, 3);
    args[0] = -10.0f - RandomRange(160);
    args[1] = RandomRange(6) + 10.0f;
    object.Spawn(808, object.position.x, object.position.y, object.direction, 1, args, 3);
}

__forceinline void ScatterShell(Object& object, bool large) {
    float args[3];
    for (int i = 0; i < (large ? 8 : 2); ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(4) + 3.0f;
        args[2] = 5.0f + (RandomRange(100) >= 50);
        object.action_values[0] = static_cast<float>(RandomRange(large ? 125 : 25));
        object.Spawn(809, object.position.x + Cos(-args[0]) * object.action_values[0],
                     object.position.y + Sin(-args[0]) * object.action_values[0], object.direction, 1, args, 3);
    }
    if (large) {
        args[0] = object.rotation.z;
        args[1] = 0;
        args[2] = 7;
        object.Spawn(809, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[2] = 8;
        object.Spawn(809, object.position.x, object.position.y, object.direction, 1, args, 3);
        args[2] = 9;
        object.Spawn(809, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

}  // namespace suwako_objects
