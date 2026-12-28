#include "battle/character.h"
#include "battle/practice.h"
#include "core/random.h"

namespace {

__forceinline void ChooseGuardHeight(Character& obj, unsigned int flags) {
    if (obj.control_mode == Character::kPractice) {
        if (g_PracticeSettings->guard_style == PracticeSettings::kStanding) {
            obj.input.vertical = 0;
        } else if (g_PracticeSettings->guard_style == PracticeSettings::kCrouching) {
            obj.input.vertical = 1;
        } else if (flags & CharacterFrameData::kStandBlock) {
            obj.input.vertical = 0;
        } else {
            obj.input.vertical = 1;
        }
    } else if (flags & CharacterFrameData::kStandBlock) {
        obj.input.vertical = 0;
    } else {
        obj.input.vertical = 1;
    }
}

} // namespace

Character::GuardResult Character::SelectGuard(unsigned int flags) {
    if (flags & CharacterFrameData::kUnblockable) {
        return kNoGuard;
    }
    if (guard_lock) {
        return kNoGuard;
    }
    if (attack_frame->frame_flags & CharacterFrameData::kAutoGuard) {
        return kAutoGuard;
    }
    if (!(attack_frame->frame_flags & CharacterFrameData::kCanGuard)) {
        return kNoGuard;
    }

    if (IsGuarding()) {
        if (!input_device) {
            ChooseGuardHeight(*this, flags);
        } else if (!input.horizontal && (flags & CharacterFrameData::kRequireDirection)) {
            return kNoGuard;
        }
    } else {
        if (!input_device) {
            bool guard = false;
            if (control_mode == kPractice) {
                input.vertical = 0;
                input.horizontal = 0;
                guard = g_PracticeSettings->guard > 0;
            } else {
                switch (g_Difficulty) {
                case 0:
                    if (RandomRange(100) < 70) {
                        guard = true;
                    }
                    break;
                case 1:
                    if (RandomRange(100) < 95) {
                        guard = true;
                    }
                    break;
                default:
                    guard = true;
                    break;
                }
            }
            if (guard) {
                if (opponent->position.x - position.x > 0) {
                    input.horizontal = -1;
                } else {
                    input.horizontal = 1;
                }
                ChooseGuardHeight(*this, flags);
            }
        }
        if (!ignore_guard_direction) {
            if ((opponent->position.x - position.x) * input.horizontal > 0 ||
                !input.horizontal) {
                return kNoGuard;
            }
        }
    }

    if (IsGrounded() && !(attack_frame->frame_flags & CharacterFrameData::kAirborne)) {
        if (input.vertical > 0) {
            if (flags & CharacterFrameData::kCrouchBlock) {
                return kCrouchGuard;
            }
            if (flags & CharacterFrameData::kStrictGuard) {
                return kNoGuard;
            }
            return kWrongCrouchGuard;
        }
        if (flags & CharacterFrameData::kStandBlock) {
            return kStandGuard;
        }
        if (flags & CharacterFrameData::kStrictGuard) {
            return kNoGuard;
        }
        return kWrongStandGuard;
    }
    return flags & CharacterFrameData::kAirBlock ? kAirGuard : kNoGuard;
}
