#include "battle/cancel.h"

namespace {

__forceinline bool StartMove(CharacterEx& player, short action) {
    player.rotation.z = 0;
    player.ResetInputHistory();
    player.SetAction(action);
    return true;
}

__forceinline bool StartAirMove(CharacterEx& player, short action) {
    player.rotation.z = 0;
    player.ResetInputHistory();
    ++player.air_moves;
    player.SetAction(action);
    return true;
}

__forceinline bool DoubleTap(const CharacterEx& player, unsigned right, unsigned left) {
    return ((player.movement_commands & right) && player.direction == 1) ||
           ((player.movement_commands & left) && player.direction == -1);
}

__forceinline bool BeginDash(CharacterEx& player, int lock, int override_lock, bool wall) {
    // Only the back dash accepts an override of the action lock.
    if ((DoubleTap(player, Character::kDoubleRight, Character::kDoubleLeft) ||
         (player.input.buttons[3] > 0 && player.input.vertical == 0 &&
          player.input.horizontal * player.direction > 0)) &&
        player.action != Character::kDashStop &&
        lock <= player.ActionLock(Character::kDashForward) && CanCancelAction(player)) {
        return StartMove(player, Character::kDashForward);
    }
    if ((DoubleTap(player, Character::kDoubleLeft, Character::kDoubleRight) ||
         (player.input.buttons[3] > 0 && player.input.vertical == 0 &&
          player.input.horizontal * player.direction < 0)) &&
        (lock <= player.ActionLock(Character::kDashBack) || override_lock) &&
        CanCancelAction(player)) {
        StartMove(player, Character::kDashBack);
        if (wall && player.WallDirection() == player.direction) {
            player.SetSequence(4);
        }
        return true;
    }
    return false;
}

__forceinline bool AirDash(CharacterEx& player, int lock, int override_lock,
                            int limit, int first_sequence, short action,
                            unsigned right, unsigned left) {
    if (player.air_moves >= limit ||
        (player.action == action && player.sequence < first_sequence)) {
        return false;
    }
    // An upward dash needs more than 100 units of height.
    if (DoubleTap(player, right, left) &&
        (lock <= player.ActionLock(action) || override_lock)) {
        if (!(player.speed.y <= 0 || player.position.y > 100)) {
            return false;
        }
        if (CanCancelAction(player)) {
            return StartAirMove(player, action);
        }
    }
    return false;
}

} // namespace

bool CharacterEx::TryJumpCancel(int lock, int override_lock) {
    if (((movement_commands & kHighJump) ||
         (input.buttons[3] > 0 && input.vertical < 0 && input.horizontal == 0) ||
         (input.vertical < 0 && input.horizontal == 0 && lock >= 40)) &&
        (lock <= ActionLock(kJumpCancel) || override_lock) && CanCancelAction(*this)) {
        return StartMove(*this, kJumpCancel);
    }
    if (((movement_commands & kHighJumpForward) ||
         (input.buttons[3] > 0 && input.vertical < 0 && input.horizontal * direction > 0) ||
         (input.vertical < 0 && input.horizontal * direction > 0 && lock >= 40)) &&
        (lock <= ActionLock(kJumpCancelForward) || override_lock) && CanCancelAction(*this)) {
        return StartMove(*this, kJumpCancelForward);
    }
    if (((movement_commands & kHighJumpBack) ||
         (input.buttons[3] > 0 && input.vertical < 0 && input.horizontal * direction < 0) ||
         (input.vertical < 0 && input.horizontal * direction < 0 && lock >= 40)) &&
        (lock <= ActionLock(kJumpCancelBack) || override_lock) && CanCancelAction(*this)) {
        return StartMove(*this, kJumpCancelBack);
    }
    return false;
}

bool CharacterEx::TryDash(int lock, int override_lock) {
    return BeginDash(*this, lock, override_lock, false);
}

bool CharacterEx::TryWallDash(int lock, int override_lock) {
    return BeginDash(*this, lock, override_lock, true);
}

bool CharacterEx::TryAirDashForward(int lock, int override_lock, int limit, int first_sequence) {
    return AirDash(*this, lock, override_lock, limit, first_sequence,
                   kAirDashForward, kDoubleRight, kDoubleLeft);
}

bool CharacterEx::TryAirDashBack(int lock, int override_lock, int limit, int first_sequence) {
    return AirDash(*this, lock, override_lock, limit, first_sequence,
                   kAirDashBack, kDoubleLeft, kDoubleRight);
}

// Flight uses degrees relative to the current facing. The action initializer
// reads the angle from the second floating-point action parameter.
bool CharacterEx::TryFlight(int lock, int override_lock, int limit) {
    if (air_moves >= limit || input.buttons[3] < 1 || (!input.horizontal && !input.vertical)) {
        return false;
    }
    if (!(speed.y <= 0 || position.y > 100)) {
        return false;
    }
    if ((lock <= ActionLock(kFlight) || override_lock) && CanCancelAction(*this)) {
        if (input.vertical > 0) {
            if (input.horizontal * direction > 0) {
                action_values[1] = -45;
            }
            if (input.horizontal * direction < 0) {
                action_values[1] = -135;
            }
            if (input.horizontal * direction == 0) {
                action_values[1] = -90;
            }
        }
        if (input.vertical < 0) {
            if (input.horizontal * direction > 0) {
                action_values[1] = 45;
            }
            if (input.horizontal * direction < 0) {
                action_values[1] = 135;
            }
            if (input.horizontal * direction == 0) {
                action_values[1] = 90;
            }
        }
        if (input.vertical == 0) {
            if (input.horizontal * direction > 0) {
                action_values[1] = 0;
            }
            if (input.horizontal * direction < 0) {
                action_values[1] = 180;
            }
            if (input.horizontal * direction == 0) {
                action_values[1] = 0;
            }
        }
        return StartAirMove(*this, kFlight);
    }
    return false;
}
