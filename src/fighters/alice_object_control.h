#pragma once

#include "fighters/alice_object_skills.h"

namespace alice_objects {

// While Alice is in action 608 the doll reads the fighter's actual button
// durations. Each press is available for the first three updates.
__forceinline bool Pressed(const Object& object, int index) {
    return object.fighter->input.buttons[index] > 0 && object.fighter->input.buttons[index] < 4;
}

__forceinline void SlowVertical(Object& object, float step) {
    if (object.speed.y > 0) {
        object.speed.y -= step;
        if (object.speed.y < 0) {
            object.speed.y = 0;
        }
    } else {
        object.speed.y += step;
        if (object.speed.y > 0) {
            object.speed.y = 0;
        }
    }
}

__forceinline void SteerDoll(Object& object) {
    if (object.fighter->input.horizontal > 0 && object.direction == -1) {
        object.direction = 1;
        object.speed.x = -object.speed.x;
    }
    if (object.fighter->input.horizontal < 0 && object.direction == 1) {
        object.direction = -1;
        object.speed.x = -object.speed.x;
    }
    if (object.direction * object.fighter->input.horizontal > 0) {
        object.speed.x += 2;
        if (object.speed.x > 10) {
            object.speed.x = 10;
        }
    } else {
        object.speed.x -= 2;
        if (object.speed.x < 0) {
            object.speed.x = 0;
        }
    }
    if (object.fighter->input.vertical < 0) {
        object.speed.y += 2;
        if (object.speed.y > 10) {
            object.speed.y = 10;
        }
    }
    if (object.fighter->input.vertical > 0) {
        object.speed.y -= 2;
        if (object.speed.y < -10) {
            object.speed.y = -10;
        }
    }
    if (object.fighter->input.vertical == 0) {
        SlowVertical(object, 2);
    }
    if (object.sequence == 0 && object.speed.x > 5) {
        object.SetSequence(1);
    }
    if (object.sequence == 1 && object.speed.x < 5) {
        object.SetSequence(0);
    }
}

__forceinline void SteerFiring(Object& object, float limit) {
    if (object.fighter->input.horizontal * object.direction > 0) {
        object.speed.x += 1;
        if (object.speed.x > limit) {
            object.speed.x = limit;
        }
    } else if (object.fighter->input.horizontal * object.direction < 0) {
        object.speed.x -= 1;
        if (object.speed.x < -limit) {
            object.speed.x = -limit;
        }
    } else {
        object.speed.x = 0;
    }
    if (object.fighter->input.vertical < 0) {
        object.speed.y += 1;
        if (object.speed.y > limit) {
            object.speed.y = limit;
        }
    }
    if (object.fighter->input.vertical > 0) {
        object.speed.y -= 1;
        if (object.speed.y < -limit) {
            object.speed.y = -limit;
        }
    }
    if (!object.fighter->input.vertical) {
        object.speed.y = 0;
    }
}

__forceinline void ClampControlled(Object& object) {
    if (object.position.y <= 0) {
        object.position.y = 0;
    }
    if (object.position.x > 1260) {
        object.position.x = 1260;
    }
    if (object.position.x < 20) {
        object.position.x = 20;
    }
}

__forceinline void StartFiring(Object& object, short sequence) {
    object.action_data[0] = 0;
    object.collision_limit = 0;
    object.SetSequence(sequence);
}

// The initial input can open with a neutral rush. Subsequent strikes can
// chain into a different direction twice after making contact.
__forceinline void StartStrike(Object& object, short from, short next, bool turn) {
    if (from == 10) {
        ++object.action_data[3];
    }
    object.action_data[0] = 0;
    if (from == 3 || from == 7) {
        ++object.action_data[3];
    }
    if (turn && from == 7) {
        object.direction = -object.direction;
    }
    object.collision_limit = 1;
    if (turn && from != 7) {
        object.direction = -object.direction;
    }
    object.SetSequence(next);
}

__forceinline void StartSpin(Object& object, short from, bool diagonal) {
    object.action_data[0] = 0;
    if (from == 3 || from == 7) {
        ++object.action_data[3];
    }
    if (diagonal) {
        object.action_values[4] = 1;
    } else if (!from) {
        object.action_values[4] = 0;
    }
    object.collision_limit = 4;
    object.speed.x = 0;
    object.speed.y = 0;
    object.SetSequence(9);
}

__forceinline bool StrikeCommand(Object& object, short from) {
    if (!from && !object.fighter->input.horizontal && !object.fighter->input.vertical) {
        StartStrike(object, from, 2, false);
        return true;
    }
    if (from != 3 && object.fighter->input.horizontal * object.direction > 0 && !object.fighter->input.vertical) {
        StartStrike(object, from, 3, false);
        return true;
    }
    if (from && from != 3 && object.fighter->input.horizontal * object.direction < 0 && !object.fighter->input.vertical) {
        StartStrike(object, from, 3, true);
        return true;
    }
    if (from != 7) {
        if (object.fighter->input.horizontal * object.direction > 0 && object.fighter->input.vertical > 0) {
            StartStrike(object, from, 6, false);
            return true;
        }
        if (from != 3 && object.fighter->input.horizontal * object.direction == 0 && object.fighter->input.vertical > 0) {
            StartStrike(object, from, 6, false);
            return true;
        }
        if (from && object.fighter->input.horizontal * object.direction < 0 && object.fighter->input.vertical > 0) {
            StartStrike(object, from, 6, true);
            return true;
        }
        if (from == 3 && object.fighter->input.horizontal * object.direction == 0 && object.fighter->input.vertical > 0) {
            StartStrike(object, from, 6, false);
            return true;
        }
    }
    if (from != 10) {
        if (object.fighter->input.horizontal * object.direction == 0 && object.fighter->input.vertical < 0) {
            StartSpin(object, from, false);
            return true;
        }
        if (object.fighter->input.horizontal * object.direction > 0 && object.fighter->input.vertical < 0) {
            StartSpin(object, from, true);
            return true;
        }
        if (object.fighter->input.horizontal * object.direction < 0 && object.fighter->input.vertical < 0) {
            object.direction = -object.direction;
            StartSpin(object, from, true);
            return true;
        }
    }
    return false;
}

__forceinline void SlowStrike(Object& object) {
    object.speed.x -= 1;
    if (object.speed.x < 0) {
        object.speed.x = 0;
    }
    SlowVertical(object, 1);
}

__forceinline void SlowDive(Object& object, float step) {
    object.parameters[1] -= step;
    if (object.parameters[1] < -0.5f) {
        object.parameters[1] = -0.5f;
        object.collision_limit = 0;
    }
    StartMotion(object);
}

__forceinline void ControlledVolley(Object& object) {
    object.fighter->PlayCharacterSound(0);
    ++object.action_data[0];
    Aim(object);
    if (object.action_values[2] < -30) {
        object.action_values[2] = -30;
    }
    if (object.action_values[2] > 30) {
        object.action_values[2] = 30;
    }
    float args[4] = {RandomRange(20) + object.action_values[2] - 10, 20, 26, 0};
    object.Spawn(858, object.position.x + object.direction * 20, object.position.y + 5,
                 object.direction, 1, args, 4);
    args[2] = 7;
    object.Spawn(800, object.position.x + object.direction * 20, object.position.y + 5,
                 object.direction, 1, args, 4);
    object.fighter->PlayCharacterSound(0);
}

} // namespace alice_objects
