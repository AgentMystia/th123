#pragma once

#include "fighters/action_update.h"
#include "core/math.h"

// Flight uses action_values[0..1] for speed and bearing in degrees.
// action_data[1..3] hold the target angle, signed turn and elapsed ticks.
namespace flight_update {

// The desired angle is relative to the facing direction. Neutral input
// leaves the previous bearing in place.
__forceinline void ReadDirection(CharacterEx& fighter) {
    if (fighter.input.vertical > 0) {
        if (fighter.input.horizontal * fighter.direction > 0) {
            fighter.action_data[1] = -45;
        } else if (fighter.input.horizontal * fighter.direction < 0) {
            fighter.action_data[1] = -135;
        } else {
            fighter.action_data[1] = -90;
        }
    } else if (fighter.input.vertical < 0) {
        if (fighter.input.horizontal * fighter.direction > 0) {
            fighter.action_data[1] = 45;
        } else if (fighter.input.horizontal * fighter.direction < 0) {
            fighter.action_data[1] = 135;
        } else {
            fighter.action_data[1] = 90;
        }
    } else if (fighter.input.horizontal * fighter.direction > 0) {
        fighter.action_data[1] = 0;
    } else if (fighter.input.horizontal * fighter.direction < 0) {
        fighter.action_data[1] = 180;
    }
}

__forceinline void Steer(CharacterEx& fighter, float turn, float weather_turn,
                         bool wrap_heading = false) {
    ++fighter.action_data[3];
    fighter.action_data[2] = fighter.action_data[1] - static_cast<short>(fighter.action_values[1]);
    if (fighter.action_data[2] > 180) {
        fighter.action_data[2] -= 360;
    }
    if (fighter.action_data[2] < -180) {
        fighter.action_data[2] += 360;
    }
    // Iku also uses the absolute bearing to pick a flight pose. Wrap it
    // after computing the turn so a boundary crossing keeps its sign.
    if (wrap_heading) {
        if (fighter.action_values[1] > 180) {
            fighter.action_values[1] -= 360;
        }
        if (fighter.action_values[1] < -180) {
            fighter.action_values[1] += 360;
        }
    }
    if (fighter.action_data[2] > 0) {
        if (fighter.weather == Character::kFreeGuardEscape) {
            fighter.action_values[1] += weather_turn;
        } else {
            fighter.action_values[1] += turn;
        }
    }
    if (fighter.action_data[2] < 0) {
        if (fighter.weather == Character::kFreeGuardEscape) {
            fighter.action_values[1] -= weather_turn;
        } else {
            fighter.action_values[1] -= turn;
        }
    }
    fighter.speed.x = Cos(fighter.action_values[1]) * fighter.action_values[0];
    fighter.speed.y = Sin(fighter.action_values[1]) * fighter.action_values[0];
    if (fighter.position.y > 680 && fighter.speed.y > 0) {
        fighter.speed.y = 0;
    }
}

__forceinline void OrientSprite(CharacterEx& fighter) {
    fighter.rotation.z = -fighter.action_values[1];
    if (fighter.speed.x < 0) {
        fighter.rotation.z = 180 - fighter.action_values[1];
    }
    if (fighter.speed.x < 0 && fighter.sequence == 1) {
        fighter.SetSequence(3);
    }
    if (fighter.speed.x >= 0 && fighter.sequence == 3) {
        fighter.SetSequence(1);
    }
    if (fighter.speed.x < 0 && fighter.sequence == 2) {
        fighter.SetSequence(4);
    }
    if (fighter.speed.x >= 0 && fighter.sequence == 4) {
        fighter.SetSequence(2);
    }
    if (fighter.sequence_time % 5 == 1) {
        fighter.CreateEffect(125,
            fighter.position.x + Cos(fighter.action_values[1]) * 100 * fighter.direction,
            fighter.position.y + Sin(fighter.action_values[1]) * 100 + 100, fighter.direction, 1);
    }
}

__forceinline bool Released(const CharacterEx& fighter, int minimum) {
    return (!fighter.input.buttons[3] && fighter.action_data[3] > minimum) || fighter.spirit <= 0;
}

__forceinline void Recover(CharacterEx& fighter, short same, short turned) {
    if (fighter.direction == 1) {
        if (fighter.position.x > fighter.opponent->position.x) {
            fighter.direction = -fighter.direction;
            fighter.speed.x = -fighter.speed.x;
            fighter.SetSequence(turned);
        } else {
            fighter.SetSequence(same);
        }
    } else {
        if (fighter.position.x < fighter.opponent->position.x) {
            fighter.direction = -fighter.direction;
            fighter.speed.x = -fighter.speed.x;
            fighter.SetSequence(turned);
        } else {
            fighter.SetSequence(same);
        }
    }
}

__forceinline bool AdvanceFlight(CharacterEx& fighter) {
    if (fighter.Advance()) {
        fighter.SetAction(Character::kFalling);
        return false;
    }
    if (action_update::EnteredSequence(fighter, 1)) {
        fighter.PlayCommonSound(31);
    }
    if (action_update::EnteredSequence(fighter, 6)) {
        fighter.SetAction(Character::kFalling);
        return false;
    }
    return true;
}

__forceinline void LandFlight(CharacterEx& fighter) {
    if (fighter.IsLanding()) {
        fighter.position.y = fighter.GroundHeight();
        fighter.gravity.y = 0;
        fighter.speed.y = 0;
        if (fighter.sequence < 5) {
            fighter.Reset();
            fighter.SetAction(215);
        } else {
            fighter.SetAction(Character::kLand);
            fighter.Stop();
        }
    }
}

// Release is tested once during movement and again on entry to recovery.
__forceinline bool CanRecover(CharacterEx& fighter, int minimum) {
    return Released(fighter, minimum) && Released(fighter, minimum);
}

__forceinline void BeginRecovery(CharacterEx& fighter) {
    fighter.Reset();
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        Recover(fighter, 5, 6);
    }
    if (fighter.sequence == 3 || fighter.sequence == 4) {
        Recover(fighter, 6, 5);
    }
}

} // namespace flight_update
