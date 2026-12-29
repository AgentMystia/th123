#pragma once

#include "fighters/flight_update.h"

namespace flight_update {

__forceinline void RecoverPose(CharacterEx& fighter, short pose) {
    fighter.action_data[0] = fighter.frame;
    if (fighter.direction == 1) {
        if (fighter.position.x > fighter.opponent->position.x) {
            fighter.direction = -fighter.direction;
            fighter.speed.x = -fighter.speed.x;
            fighter.SetSequence(pose);
            fighter.SetFrame(fighter.action_data[0]);
        } else {
            fighter.SetSequence(pose);
            fighter.SetFrame(fighter.action_data[0]);
        }
    } else {
        if (fighter.position.x < fighter.opponent->position.x) {
            fighter.direction = -fighter.direction;
            fighter.speed.x = -fighter.speed.x;
            fighter.SetSequence(pose);
            fighter.SetFrame(fighter.action_data[0]);
        } else {
            fighter.SetSequence(pose);
            fighter.SetFrame(fighter.action_data[0]);
        }
    }
}

// Forward, vertical and backward flight use different recovery sequences.
// Preserve the frame when braking halfway through a change of pose.
__forceinline void RecoverFlight(CharacterEx& fighter) {
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        Recover(fighter, 9, 9);
    }
    if (fighter.sequence == 3) {
        RecoverPose(fighter, 9);
    }
    if (fighter.sequence == 4 || fighter.sequence == 5) {
        Recover(fighter, 10, 10);
    }
    if (fighter.sequence == 6 || fighter.sequence == 7) {
        Recover(fighter, 11, 11);
    }
    if (fighter.sequence == 8) {
        RecoverPose(fighter, 11);
    }
}

// Patchouli and Iku choose their flight pose from the current heading.
__forceinline bool AdvancePose(CharacterEx& fighter) {
    if (fighter.Advance()) {
        fighter.SetAction(Character::kFalling);
        return false;
    }
    if (action_update::EnteredSequence(fighter, 1)) {
        fighter.PlayCommonSound(31);
        if (fighter.action_values[1] >= 135 || fighter.action_values[1] <= -135) {
            fighter.SetSequence(6);
            return false;
        }
        if (fighter.action_values[1] > 45 || fighter.action_values[1] < -45) {
            fighter.SetSequence(4);
            return false;
        }
    }
    if (action_update::EnteredSequence(fighter, 9)) {
        fighter.SetSequence(5);
    }
    if (action_update::EnteredSequence(fighter, 10)) {
        fighter.SetAction(Character::kFalling);
        return false;
    }
    if (action_update::EnteredSequence(fighter, 11)) {
        fighter.SetAction(Character::kFalling);
        return false;
    }
    ReadDirection(fighter);
    return true;
}

} // namespace flight_update
