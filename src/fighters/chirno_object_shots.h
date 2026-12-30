#pragma once

#include "fighters/chirno_object_motion.h"

namespace chirno_objects {

__forceinline void HeavyTrail(Object& object) {
    if (object.sequence_time % 4 == 0) {
        float args[3] = {static_cast<float>(RandomRange(360)), RandomRange(8) + 10.0f, 3};
        object.Spawn(801, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence_time % 5 == 0) {
        float args[3] = {object.parameters[0], static_cast<float>(object.sequence_time * 6), 1};
        object.Spawn(801, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    if (object.sequence_time % 3 == 0) {
        float args[3] = {static_cast<float>(RandomRange(360)),
                         static_cast<float>(RandomRange(8)), 2};
        object.Spawn(801, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

__forceinline void GroundSpray(Object& object, float& flake) {
    object.fighter->PlayCharacterSound(1);
    float args[3] = {0, 0, 1};
    object.Spawn(802, object.position.x, object.position.y, object.direction, 1, args, 3);
    for (flake = 0; flake < 5; ++flake) {
        args[0] = 20 - object.parameters[0] - flake * 10 + RandomRange(8) - 4;
        args[1] = RandomRange(6) + 17.5f;
        args[2] = 0;
        object.Spawn(802, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
    for (flake = 0; flake < 12; ++flake) {
        args[0] = flake * 30 + RandomRange(8) - 4;
        args[1] = 25;
        args[2] = 2;
        if (Sin(-args[0]) >= 0) {
            object.action_data[0] = -1;
        } else {
            object.action_data[0] = 1;
        }
        object.Spawn(802, object.position.x, object.position.y, object.direction,
                     static_cast<char>(object.action_data[0]), args, 3);
    }
    for (float i = 0; i < 12; ++i) {
        args[0] = -static_cast<float>(RandomRange(180));
        args[1] = RandomRange(15) + 10.0f;
        args[2] = 3;
        object.Spawn(802, object.position.x, object.position.y, object.direction, 1, args, 3);
    }
}

// Both coordinates use the cosine of the launch angle in the game.
__forceinline void TossShard(Object& object, short action, float* args, float sequence) {
    args[0] = -static_cast<float>(RandomRange(180));
    args[1] = RandomRange(6) + 8.0f;
    args[2] = sequence;
    object.Spawn(action, object.position.x + args[1] * 3 * Cos(-args[0]) * object.direction,
                 action == 808 ?
                     object.position.y + args[1] * 3 * Cos(-args[0]) + object.scale.y * 24 :
                     object.position.y + args[1] * 3 * Cos(-args[0]),
                 object.direction, 1, args, 3);
}

__forceinline void BreakIce(Object& object, short action) {
    object.fighter->PlayCharacterSound(4);
    float args[3];
    for (int i = 0; i < 4; ++i) {
        TossShard(object, action, args, 6);
        TossShard(object, action, args, 7);
        object.fighter->ShakeCamera(3);
    }
}

__forceinline bool Fall(Object& object, short action, float gravity) {
    if (object.sequence_time % 4 == 0) {
        Flake(object, action, 10, 2, 4);
    }
    if (object.sequence_time % 5 == 0) {
        Flake(object, action, 100, 10, 3);
    }
    if (object.position.x > 1380 || object.position.x < -100 || object.position.y < -100) {
        return false;
    }
    object.speed.y -= gravity;
    return true;
}

} // namespace chirno_objects
