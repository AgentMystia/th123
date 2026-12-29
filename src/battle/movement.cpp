#include "battle/character.h"
#include "battle/practice.h"
#include "core/random.h"

bool Character::IsGrounded() {
    return OnGround() & !airborne;
}

void Character::Move() {
    if (hit_stop || opponent->time_stop) {
        return;
    }
    if (clamp_horizontal) {
        float dx = direction * (speed.x + push_x + opponent->recoil_x) *
                   movement_scale.x;
        if (dx * WallDirection() >= 0 && !StepBlocked(dx)) {
            position.x += dx;
        }
        if (position.x < kWallMargin) {
            position.x = kWallMargin;
        }
        if (position.x > kStageWidth - kWallMargin) {
            position.x = kStageWidth - kWallMargin;
        }
    } else {
        position.x += direction * (speed.x + opponent->recoil_x) * movement_scale.x;
    }
    position.y += speed.y * movement_scale.y;
    if (clamp_vertical && IsGrounded()) {
        position.y = GroundHeight();
    }
}

void Character::GroundMovement() {
    if (IsGrounded()) {
        air_moves = 0;
        air_dashes = 0;
    }
    if (pattern->action_lock || !IsGrounded() ||
        action == kJump || action == kJumpForward || action == kJumpBack) {
        return;
    }

    if (input.vertical < 0) {
        FaceOpponent();
        if (!input.horizontal) {
            if (action != kJump) {
                SetAction(kJump);
            }
        } else if (input.horizontal * direction > 0) {
            if (action != kJumpForward) {
                SetAction(kJumpForward);
            }
        } else if (input.horizontal * direction < 0 && action != kJumpBack) {
            SetAction(kJumpBack);
        }
        return;
    }

    if (input.vertical > 0) {
        // Both comparisons occur in the original, with their operands reversed.
        // The second branch cannot start a crouch after the first one fails.
        if (action != kCrouching && action != kStartCrouch) {
            SetAction(kStartCrouch);
        } else if (action != kStartCrouch && action != kCrouching) {
            SetAction(kCrouching);
        }
    } else if (input.horizontal) {
        FaceOpponent();
        if (input.horizontal * direction > 0) {
            if (action != kWalkForward) {
                SetAction(kWalkForward);
            }
        } else if (action != kWalkBack) {
            SetAction(kWalkBack);
        }
    } else if (action == kStartCrouch || action == kCrouching) {
        SetAction(kStandUp);
    } else if (action != kIdle && action != kStandUp && action != kLand) {
        SetAction(kIdle);
    }
    FaceOpponent();
}

void Character::AirRecovery() {
    if (attack_frame->frame_flags & CharacterFrameData::kNoAirRecovery ||
        limit >= 100 || hp <= 0 || IsGrounded()) {
        return;
    }
    if (recovery_delay) {
        --recovery_delay;
        return;
    }

    if (!input_device && control_mode == kPractice) {
        switch (g_PracticeSettings->air_recovery) {
        case PracticeSettings::kForward:
            limit = 0;
            FaceOpponent();
            SetAction(kRecoverForward);
            break;
        case PracticeSettings::kBack:
            limit = 0;
            FaceOpponent();
            SetAction(kRecoverBack);
            break;
        case PracticeSettings::kRandom:
            limit = 0;
            FaceOpponent();
            SetAction(static_cast<short>(kRecoverForward + RandomRange(2)));
            break;
        }
    } else if (input.horizontal &&
               (input.buttons[0] | input.buttons[1] | input.buttons[2] | input.buttons[3])) {
        limit = 0;
        FaceOpponent();
        if (input.horizontal * direction > 0) {
            SetAction(kRecoverForward);
        } else {
            SetAction(kRecoverBack);
        }
    }
}

void Character::UpdateActions() {
    if (hit_stop || opponent->time_stop) {
        return;
    }
    if (IsBasicAction()) {
        GroundMovement();
        if (!limit_delay) {
            limit = 0;
        }
    }
    if (action >= kFirstHit && action < kFirstGuard && position.y > 0) {
        AirRecovery();
    }
    if (action < kFirstSkill && buffer_time <= 6) {
        ResetInputBuffer();
    }
    HandleInput();
}

namespace {

__forceinline void LimitFallSpeed(CharacterEx& player) {
    if (player.speed.x > 10) {
        player.speed.x = 10;
    }
    if (player.speed.x < -10) {
        player.speed.x = -10;
    }
}

} // namespace

bool CharacterEx::CheckLedge() {
    if (airborne || IsGrounded()) {
        return false;
    }
    if (position.y - GroundHeight() <= kStepHeight || action == 98 || action == kLastDown) {
        position.y = GroundHeight();
        return false;
    }
    if (action >= kFirstHit && action <= kLastHit) {
        rotation.z = 0;
        knockback.y = 0;
        knockback.x = -speed.x;
        scale.x = 1;
        scale.y = 1;
        SetAction(71);
        rotation.z = 0;
        gravity.y = 0.5f;
        return true;
    }
    // Story actions have their own fall animation and retain their scale.
    if (action >= 700 && action <= 799) {
        rotation.z = 0;
        gravity.y = 0.5f;
        SetAction(704);
        rotation.z = 0;
        speed.y = 0;
        gravity.y = 0.5f;
        LimitFallSpeed(*this);
        return true;
    }
    speed.y = 0;
    gravity.y = 0.5f;
    rotation.z = 0;
    LimitFallSpeed(*this);
    gravity.y = 0.5f;
    scale.x = 1;
    scale.y = 1;
    SetAction(kFalling);
    return true;
}

// In 1.10a both variants always allow the caller to continue.
bool CharacterEx::CheckAttackTransition(bool) {
    return false;
}

bool CharacterEx::IsLanding() {
    return position.y <= GroundHeight() && speed.y < 0 && !airborne;
}
