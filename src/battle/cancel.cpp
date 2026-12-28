#include "battle/character.h"
#include "core/math.h"

void CharacterEx::SetHorizontalSpeed(float speed_x) {
    speed.x = speed_x * horizontal_scale;
    if (speed_x > 0) {
        speed.x += speed_bonus * 0.5f;
    }
    if (speed_x < 0) {
        speed.x -= speed_bonus * 0.5f;
    }
}

void CharacterEx::TrackOpponent(float maximum, float minimum) {
    aim_angle = -Atan2(opponent->position.y - position.y,
                       direction * (opponent->position.x - position.x));
    if (aim_angle < minimum) {
        aim_angle = minimum;
    }
    if (aim_angle > maximum) {
        aim_angle = maximum;
    }
}

void CharacterEx::GainCardGauge(int amount) {
    card_gauge += static_cast<short>(amount * card_gain_scale);
}

bool CharacterEx::TryCycleCard() {
    // Consume a fresh AB press so it cannot also activate the next card.
    if (input.buttons[4] == 1 && action <= kLastSkill) {
        input.buttons[4] = 4;
        CycleCard();
        return true;
    }
    return false;
}

bool CharacterEx::CanUseSkill() {
    // A skill cancel out of a normal attack requires contact and cannot follow a parry.
    if (spirit >= kOrbCapacity &&
        ((action > kLastNormal && collision != kParried && collision != kNoContact) ||
         action < kFirstSkill)) {
        return true;
    }
    return false;
}

bool CharacterEx::TryHighJump() {
    if (input.vertical < 0) {
        if (input.horizontal * direction > 0) {
            rotation.z = 0;
            ResetInputHistory();
            SetAction(kJumpCancelForward);
            return true;
        }
        if (input.horizontal * direction < 0) {
            rotation.z = 0;
            ResetInputHistory();
            SetAction(kJumpCancelBack);
            return true;
        }
        if (input.horizontal == 0) {
            rotation.z = 0;
            ResetInputHistory();
            SetAction(kJumpCancel);
            return true;
        }
    }
    return false;
}

namespace {

__forceinline bool BeginEscape(CharacterEx& player, short action) {
    player.rotation.z = 0;
    player.ResetInputHistory();
    player.SetAction(action);
    if (player.weather != Character::kFreeGuardEscape) {
        player.BreakOrbs(1);
    }
    return true;
}

} // namespace

bool CharacterEx::TryGuardEscape() {
    if (!(movement_commands & kDoubleD) || guard_escape_locked) {
        return false;
    }
    if (action < kFirstGuard || action > kLastGroundGuard) {
        return false;
    }
    if (max_spirit < kOrbCapacity && weather != kFreeGuardEscape) {
        return false;
    }
    if (input.vertical > 0) {
        if (input.horizontal * direction > 0) {
            return BeginEscape(*this, kEscapeDown);
        } else if (input.horizontal * direction < 0) {
            return BeginEscape(*this, kEscapeDownBack);
        } else if (!input.horizontal) {
            return BeginEscape(*this, kEscapeDown);
        }
    } else if (input.horizontal * direction > 0) {
        return BeginEscape(*this, kEscapeForward);
    } else {
        return BeginEscape(*this, kEscapeBack);
    }
    return false;
}

bool CharacterEx::TryAirGuardEscape() {
    if (!(movement_commands & kDoubleD) || guard_escape_locked ||
        action != kAirGuardAction || (max_spirit < kOrbCapacity && weather != kFreeGuardEscape)) {
        return false;
    }
    if (input.horizontal * direction > 0) {
        return BeginEscape(*this, kEscapeAirForward);
    } else {
        return BeginEscape(*this, kEscapeAirBack);
    }
}

void CharacterEx::StartSpell(short id, int action_lock) {
    if (action_lock >= 10) {
        combo_flags |= 0x10;
    }
    SetAction(id);
    ResetInputHistory();
    rotation.z = 0;
}

void CharacterEx::StartSkill(short id, int action_lock) {
    if (action_lock >= 10) {
        combo_flags |= 8;
    }
    SetAction(id);
    ResetInputHistory();
    rotation.z = 0;
}

void CharacterEx::StartSkill(short id, short index, int action_lock) {
    if (action_lock >= 10) {
        combo_flags |= 8;
    }
    SetAction(id, index);
    ResetInputHistory();
    rotation.z = 0;
}

void CharacterEx::TurnKeepingSpeed() {
    if (direction == 1 && position.x > opponent->position.x) {
        direction = -1;
        speed.x = -speed.x;
    }
    if (direction == -1 && position.x < opponent->position.x) {
        direction = 1;
        speed.x = -speed.x;
    }
}
