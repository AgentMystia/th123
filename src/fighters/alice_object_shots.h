#pragma once

#include "fighters/alice_object_motion.h"

namespace alice_objects {

__forceinline void ShotPair(Object& object, float* args, int x, float y, short action = 800) {
    object.Spawn(action, object.position.x + object.direction * x, object.position.y + y,
                 object.direction, 1, args, 4);
    args[2] = 7;
    object.Spawn(action, object.position.x + object.direction * x, object.position.y + y,
                 object.direction, 1, args, 4);
}

__forceinline void DollVolley(Object& object, bool heavy = false) {
    object.fighter->PlayCharacterSound(0);
    ++object.action_data[0];
    if (heavy) {
        object.action_values[2] = -Atan2(object.fighter->opponent->position.y + 100 - object.position.y,
                                          object.direction * (object.fighter->opponent->position.x - object.position.x));
    } else {
        Aim(object);
    }
    if (!heavy && object.parameters[2] == 1) {
        if (object.action_values[2] < 20) {
            object.action_values[2] = 20;
        }
        if (object.action_values[2] > 60) {
            object.action_values[2] = 60;
        }
    } else {
        if (object.action_values[2] < -20) {
            object.action_values[2] = -20;
        }
        if (object.action_values[2] > 20) {
            object.action_values[2] = 20;
        }
    }
    float args[4] = {RandomRange(20) + object.action_values[2] - 10, heavy ? 17.5f : 12.5f, 0,
                     object.action_data[0] * 35.0f};
    ShotPair(object, args, 20, 5);
    object.fighter->PlayCharacterSound(0);
}

__forceinline bool ShotOutside(const Object& object) {
    return object.position.x > 1380 || object.position.x < -100 ||
           object.position.y > 1000 || object.position.y < -160;
}

__forceinline bool Brake(Object& object, bool timed_out) {
    if (timed_out || std::fabs(object.opponent->position.x - object.position.x) < 300) {
        ++object.action_data[1];
    }
    if (object.action_data[1] > 0) {
        object.speed.x -= 4;
        if (object.speed.x < 0) {
            object.speed.x = 0;
            return true;
        }
    }
    return false;
}

__forceinline void SlowBullet(Object& object) {
    object.parameters[1] -= 2;
    if (object.parameters[1] < 0.5f) {
        object.parameters[1] = 0.5f;
    }
}

__forceinline void AimDoll(Object& object, int sound) {
    object.fighter->PlayCharacterSound(sound);
    ++object.action_data[0];
    Aim(object);
    if (object.action_values[2] < -80) {
        object.action_values[2] = -80;
    }
    if (object.action_values[2] > 80) {
        object.action_values[2] = 80;
    }
}

__forceinline void RememberSlot(Object& object) {
    object.fighter->doll_x[object.doll_slot] = object.position.x;
    object.fighter->doll_y[object.doll_slot] = object.position.y;
}

__forceinline void PlaceDoll(Object& object) {
    short last = 1;
    if (object.fighter->skill_levels[3] == 2 || object.fighter->skill_levels[11] == 2) {
        last = 2;
    }
    if (object.fighter->skill_levels[3] == 3 || object.fighter->skill_levels[11] == 3) {
        last = 2;
    }
    if (object.fighter->skill_levels[3] == 4 || object.fighter->skill_levels[11] == 4) {
        last = 3;
    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
    if (object.fighter->doll_counts[Alice::kPlaced] < 0) {
        return;
    }
#endif
    if (object.fighter->doll_counts[Alice::kPlaced] <= last) {
        object.doll_slot = object.fighter->doll_counts[Alice::kPlaced];
        ++object.fighter->doll_counts[Alice::kPlaced];
        RememberSlot(object);
        object.SetSequence(8);
    }
}

__forceinline bool SpellDoll(const Object& object) {
    return (object.fighter->action == 609 || object.fighter->action == 659) &&
           object.fighter->sequence == 1;
}

__forceinline void FaceOpponent(Object& object) {
    const float& x = object.position.x;
    if (x > object.opponent->position.x) {
        object.direction = -1;
    }
    if (x < object.opponent->position.x) {
        object.direction = 1;
    }
}

} // namespace alice_objects
