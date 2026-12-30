#include "fighters/suika.h"

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/flight_update.h"
#include "fighters/suika_attacks.h"
#include "fighters/suika_skills.h"
#include "fighters/suika_spells.h"
// Keep regular inline <math.h> helpers out-of-line inside __forceinline action helpers.
#pragma inline_depth(0)
#include "fighters/suika_story.h"
#include "fighters/spell_update.h"
#include "fighters/story_update.h"

namespace {

using namespace action_update;

__forceinline void WakeupSlide(Suika& fighter, float speed) {
    fighter.CheckLedge();
    if (FinishWakeup(fighter)) {
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = speed;
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.Stop();
    }
    if (fighter.sequence == 2 && fighter.frame == 5 && !fighter.frame_time) {
        FaceAfterWakeup(fighter);
    }
}

// Suika keeps accelerating while falling. Her high jump has no terminal speed.
__forceinline void HighJumpMotion(Suika& fighter, float x, float y, float gravity) {
    if (fighter.IsGrounded() || fighter.speed.y > 0) {
        fighter.graze_time = 2;
    }
    if (fighter.sequence > 0) {
        fighter.speed.y -= fighter.gravity.y;
    }
    if (fighter.sequence == 1 && fighter.speed.y < 4) {
        fighter.SetSequence(2);
    }
    fighter.Advance();
    if (EnteredSequence(fighter, 1)) {
        fighter.SetHorizontalSpeed(x);
        fighter.speed.y = y;
        fighter.gravity.y = gravity;
        fighter.preserve_speed = false;
        fighter.CreateEffect(63, fighter.position.x, fighter.position.y, fighter.direction, 1);
    }
}

__forceinline void SteerFlight(Suika& fighter, bool homing) {
    flight_update::Steer(fighter, homing ? 0.25f : 0.5f, homing ? 0.75f : 1.5f);
    fighter.action_values[0] += 0.3f;
    if (fighter.action_values[0] > 12) {
        fighter.action_values[0] = 12;
    }
    if (fighter.weather == Character::kFreeGuardEscape) {
        fighter.SpendSpirit(homing ? 10 : 5, 1);
    } else {
        fighter.SpendSpirit(homing ? 15 : 10, homing ? 60 : 1);
    }
    flight_update::OrientSprite(fighter);
}

} // namespace

void Suika::Update() {
    using namespace action_update;
    using namespace suika_update;

    center_x = 0;
    center_y = 80;
    if (spirit_drain_time > 0) {
        --spirit_drain_time;
        if (opponent->hp <= 0 || hp <= 0) {
            spirit_drain_time = 0;
        }
        opponent->SpendSpirit(2, 30);
    }
    if (giant_time > 0) {
        --giant_time;
        if (opponent->hp <= 0 || hp <= 0) {
            giant_time = 0;
        }
        defense_scale *= 0.5f;
    }
    if (mist_active && position.y <= GroundHeight() &&
        !(attack_frame->frame_flags & CharacterFrameData::kAirborne)) {
        mist_active = false;
    }
    if (action == 501) {
        if (sequence <= 1 || (sequence == 2 && frame <= 4)) {
            float threshold = 0;
            if (skill_levels[0] >= 1) {
                threshold = 250;
            }
            if (skill_levels[0] >= 3) {
                threshold = 500;
            }
            if (skill_levels[0] >= 4) {
                threshold = 750;
            }
            if (accumulated_damage < threshold) {
                stagger_scale = 0;
            }
        }
    }
    if (hit_stop || opponent->time_stop) {
        return;
    }
    bool toCrouch;
    switch (action) {
    case kIdle:
        CheckLedge();
        if (speed.x == 0) {
            preserve_speed = false;
        }
        BrakeOnGround(*this);
        break;
    case kStartCrouch:
        CheckLedge();
        BrakeOnGround(*this);
        if (Advance() && !frame) {
            toCrouch = true;
            goto changeStance;
        }
        return;
    case kCrouching:
        CheckLedge();
        BrakeOnGround(*this);
        break;
    case kStandUp:
        CheckLedge();
        BrakeOnGround(*this);
        if (Advance() && !frame) {
            toCrouch = false;
            goto changeStance;
        }
        return;
    case kWalkForward:
        CheckLedge();
        SetHorizontalSpeed(5.5f);
        break;
    case kWalkBack:
        CheckLedge();
        SetHorizontalSpeed(-5.5f);
        break;
    case kJump:
        Jump(*this, 0, 16, 0.75f);
        return;
    case kJumpForward:
        Jump(*this, 8, 16, 0.75f);
        return;
    case kJumpBack:
        Jump(*this, -8, 16, 0.75f);
        return;
    case kFalling:
        if (gravity.y == 0) {
            gravity.y = 0.6f;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        break;
    case kLand:
        CheckLedge();
        Stop();
        if (Advance()) {
            if (!input.vertical) {
                SetAction(kIdle);
            } else {
                SetAction(kCrouching);
            }
        }
        return;
    case kFirstWakeup:
        WakeupSlide(*this, 15);
        return;
    case 198:
        WakeupSlide(*this, -15);
        return;
    case kLastWakeup:
        CheckLedge();
        if (FinishWakeup(*this)) {
            return;
        }
        if (EnteredFrame(*this, 11)) {
            FaceAfterWakeup(*this);
        }
        return;

    case kDashForward: {
        CheckLedge();
        preserve_speed = true;
        Advance();
        if (sequence == 1) {
            DashDust(*this, false);
            if (input.vertical < 0) {
                if (input.horizontal * direction > 0) {
                    SetAction(212);
                } else {
                    SetAction(211);
                }
                return;
            }
            ++action_data[0];
            const int horizontal = input.horizontal * direction;
            if (horizontal <= 0 ||
                action_data[0] > 60) {
                SetAction(Character::kDashStop);
                return;
            }
        }
        if (!sequence && frame == 3 && !frame_time) {
            SetHorizontalSpeed(10);
            DashBurst(*this, 80, 80);
        }
        return;
    }
    case kDashBack: {
        CheckLedge();
        preserve_speed = true;
        Advance();
        if (sequence == 1) {
            DashDust(*this, true);
            ++action_data[0];
            const int horizontal = input.horizontal * direction;
            if ((horizontal >= 0 && action_data[0] >= 10) || action_data[0] > 60) {
                SetAction(205);
                return;
            }
        }
        if (!sequence && frame == 3 && !frame_time) {
            SetHorizontalSpeed(-10);
            CreateEffect(125, position.x + 80 * direction,
                         position.y + 80, -direction, 1);
            CreateEffect(126, position.x, position.y + 80,
                         -direction, 1);
            PlayCommonSound(31);
        }
        return;
    }
    case kAirDashForward: {
        speed.y -= gravity.y;
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(kLand);
            return;
        }
        if (sequence == 1 || sequence == 2) {
            DashDust(*this, false);
        }
        if (sequence == 1 && sequence_time >= 16) {
            NextSequence();
            TurnKeepingSpeed();
            return;
        }
        Advance();
        if (!sequence && EnteredFrame(*this, 2)) {
            action_data[0] = 0;
            SetHorizontalSpeed(11.0f);
            speed.y = 4;
            gravity.y = 0.5f;
            DashBurst(*this, 80, 110);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;
    }
    case kAirDashBack: {
        speed.y -= gravity.y;
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(kLand);
            return;
        }
        if (sequence < 2) {
            DashDust(*this, true);
        }
        if (sequence == 1 && sequence_time >= 16) {
            NextSequence();
            TurnKeepingSpeed();
            return;
        }
        Advance();
        if (!sequence && EnteredFrame(*this, 2)) {
            SetHorizontalSpeed(-11.0f);
            speed.y = 4;
            gravity.y = 0.5f;
            BackDashBurst(*this, 120);
        }
        if (EnteredSequence(*this, 3)) {
            TurnKeepingSpeed();
        }
        return;
    }
    case kDashStop: {
        CheckLedge();
        speed.x -= 0.5f;
        if (speed.x < 0) {
            speed.x = 0;
            preserve_speed = false;
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            preserve_speed = false;
        }
        return;
    }
    case 205: {
        CheckLedge();
        speed.x += 0.5f;
        if (speed.x > 0) {
            speed.x = 0;
            preserve_speed = false;
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            preserve_speed = false;
        }
        return;
    }
    case kJumpCancel:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJumpMotion(*this, 0, 21, 0.75f);
        return;
    case kJumpCancelForward:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJumpMotion(*this, 10, 16, 0.7f);
        return;
    case kJumpCancelBack:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJumpMotion(*this, -10, 16, 0.7f);
        return;
    case 211:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJumpMotion(*this, 3, 19, 0.75f);
        return;
    case 212:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJumpMotion(*this, 10, 16, 0.7f);
        return;
    // Flight and guard escapes
    case kFlight:
        if (Advance()) {
            SetAction(Character::kFalling);
            return;
        }
        if (!sequence_time && !frame_time && !frame && sequence == 1) {
            PlayCommonSound(31);
        }
        if (!sequence_time && !frame_time && !frame && sequence == 6) {
            SetAction(Character::kFalling);
            return;
        }
        flight_update::ReadDirection(*this);
        if (sequence == 5 || sequence == 6) {
            speed.y -= gravity.y;
        }
        if (sequence > 0 && sequence < 5) {
            SteerFlight(*this, false);
            if (flight_update::CanRecover(*this, 10)) {
                flight_update::BeginRecovery(*this);
                return;
            }
        }
        if (IsLanding()) {
            position.y = GroundHeight();
            speed.y = 0;
            if (sequence < 5) {
                Reset();
                SetAction(215);
                return;
            }
            SetAction(kLand);
            Stop();
        }
        return;
    case 215:
        CheckLedge();
        if (speed.x > 0) {
            speed.x -= 0.75f;
            if (speed.x < 0) {
                speed.x = 0;
            }
        }
        if (speed.x < 0) {
            speed.x += 0.75f;
            if (speed.x > 0) {
                speed.x = 0;
            }
        }
        AdvanceOrIdle(*this);
        return;
    case 217:
        if (Advance()) {
            SetAction(Character::kFalling);
            return;
        }
        if (!sequence_time && !frame_time && !frame && sequence == 1) {
            PlayCommonSound(31);
        }
        if (!sequence_time && !frame_time && !frame && sequence == 6) {
            SetAction(Character::kFalling);
            return;
        }
        action_data[1] = static_cast<short>(Atan2(
            opponent->position.y + 100 - position.y,
            (opponent->position.x - position.x) * direction));
        if (sequence == 5 || sequence == 6) {
            speed.y -= gravity.y;
        }
        if (sequence > 0 && sequence < 5) {
            SteerFlight(*this, true);
            if (flight_update::CanRecover(*this, 20)) {
                flight_update::BeginRecovery(*this);
                return;
            }
        }
        if (IsLanding()) {
            position.y = GroundHeight();
            gravity.y = 0;
            speed.y = 0;
            if (sequence < 5) {
                Reset();
                SetAction(215);
                return;
            }
            SetAction(kLand);
            Stop();
        }
        return;
    case kEscapeDown:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJumpMotion(*this, 0, 21, 0.75f);
        return;
    case 221:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJumpMotion(*this, 10, 16, 0.7f);
        return;
    case kEscapeDownBack:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJumpMotion(*this, -10, 16, 0.7f);
        return;
    case kEscapeForward: {
        CheckLedge();
        preserve_speed = true;
        Advance();
        if (sequence == 1) {
            DashDust(*this, false);
            ++action_data[0];
            const int horizontal = input.horizontal * direction;
            if ((horizontal <= 0 && action_data[0] > 9) ||
                action_data[0] > 60) {
                SetAction(Character::kDashStop);
                return;
            }
        }
        if (!sequence && frame == 3 && !frame_time) {
            SetHorizontalSpeed(5);
            DashBurst(*this, 80, 80);
        }
        return;
    }
    case kEscapeBack: {
        CheckLedge();
        preserve_speed = true;
        Advance();
        if (sequence == 1) {
            DashDust(*this, true);
            ++action_data[0];
            const int horizontal = input.horizontal * direction;
            if ((horizontal >= 0 && action_data[0] >= 10) || action_data[0] > 60) {
                SetAction(205);
                return;
            }
        }
        if (!sequence && frame == 3 && !frame_time) {
            SetHorizontalSpeed(-10);
            CreateEffect(125, position.x + 80 * direction,
                         position.y + 80, -direction, 1);
            CreateEffect(126, position.x, position.y + 80,
                         -direction, 1);
            PlayCommonSound(31);
        }
        return;
    }
    case kEscapeAirBack: {
        speed.y -= gravity.y;
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(kLand);
            return;
        }
        if (sequence < 2) {
            DashDust(*this, true);
        }
        if (Advance()) {
            SetAction(Character::kFalling);
        }
        if (!sequence && EnteredFrame(*this, 2)) {
            SetHorizontalSpeed(-11.0f);
            speed.y = 4;
            gravity.y = 0.5f;
            BackDashBurst(*this, 120);
        }
        if (EnteredSequence(*this, 3)) {
            TurnKeepingSpeed();
        }
        return;
    }
    case kEscapeAirForward: {
        speed.y -= gravity.y;
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(kLand);
            return;
        }
        if (sequence == 1 || sequence == 2) {
            DashDust(*this, false);
        }
        if (Advance()) {
            SetAction(Character::kFalling);
        }
        if (!sequence && EnteredFrame(*this, 2)) {
            action_data[0] = 0;
            SetHorizontalSpeed(11.0f);
            speed.y = 4;
            gravity.y = 0.5f;
            DashBurst(*this, 80, 110);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;
    }

    case 300:
    case 330:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        BrakeSlide(*this, 0.5f);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            speed.x = 4;
        }
        if (EnteredFrame(*this, 4)) {
            Swing(*this, 28);
        }
        return;
    case 301:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        HoldStrike(*this);
        BrakeSlide(*this, 0.5f);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 3) && charging) {
                ChargeFlash(*this, 43, 150);
                return;
            }
            if (EnteredFrame(*this, 6)) {
                Swing(*this, 29);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 2)) {
                speed.x = 10;
            }
            if (EnteredFrame(*this, 4)) {
                Swing(*this, 29);
            }
        }
        return;
    case 302:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        HoldStrike(*this);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 3) && charging) {
                ChargeFlash(*this, 16, 135);
                return;
            }
            if (EnteredFrame(*this, 6)) {
                StrikeBurst(*this, 0);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 4)) {
            StrikeBurst(*this, 3);
        }
        return;
    case 303:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        HoldStrike(*this);
        if (preserve_speed > 0) {
            BrakeSlide(*this, 0.6f);
        }
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kCrouching);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 3)) {
                PlayCommonSound(28);
                speed.x = 8;
                preserve_speed = false;
            }
            if (frame >= 3) {
                BrakeForward(*this, 0.8f);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 2)) {
                ImpactPair(*this, 175, 85, 4, -10);
                speed.x = 9.5f;
                preserve_speed = false;
            }
            if (frame >= 2) {
                BrakeForward(*this, 0.5f);
            }
        }
        return;
    case 304:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        HoldStrike(*this);
        if (preserve_speed > 0) {
            BrakeSlide(*this, 0.6f);
        }
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kCrouching);
            return;
        }
        if (!sequence) {
            if (frame >= 6) {
                BrakeForward(*this, 0.5f);
            }
            if (EnteredFrame(*this, 4)) {
                if (charging) {
                    NextSequence();
                    CreateEffect(62, position.x + 34 * direction, position.y + 40, direction, 1);
                    return;
                }
                speed.x = 15;
                preserve_speed = false;
                PlayCommonSound(29);
            }
        }
        if (sequence == 1) {
            if (frame >= 3) {
                BrakeForward(*this, 0.5f);
            }
            if (EnteredFrame(*this, 1)) {
                speed.x = 22.5f;
                preserve_speed = false;
                PlayCommonSound(29);
            }
        }
        return;
    case 305:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (frame > 16) {
            BrakeForward(*this, 0.6f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(28);
        }
        if (EnteredFrame(*this, 16)) {
            PlayCommonSound(29);
            collision = kNoContact;
        }
        return;
    case 306:
        speed.y -= gravity.y;
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            speed.y = gravity.y = 0;
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(28);
        }
        return;
    case 307:
        HoldStrike(*this);
        if (sequence == 1) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                if (collision == kNoContact) {
                    SetSequence(1);
                } else {
                    SetAction(kLand);
                }
                position.y = GroundHeight();
                Stop();
                return;
            }
            if (frame >= 3) {
                speed.x += 0.2f;
                if (speed.x > -2) {
                    speed.x = -2;
                }
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
        }
        if (!sequence && EnteredFrame(*this, 3)) {
            ImpactPair(*this, 154, 62, 1, 10);
            speed.x = -12.5f;
            speed.y = 6;
            gravity.y = 0.5f;
        }
        return;
    case 308:
        HoldStrike(*this);
        speed.y -= gravity.y;
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            gravity.y = speed.y = 0;
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredFrame(*this, 6)) {
            collision = kNoContact;
            collision_limit = 1;
            speed.x = -4;
            speed.y = 7;
            gravity.y = 0.5f;
            PlayCommonSound(29);
            ImpactPair(*this, 145, -55, 1, 45);
        }
        return;
    case 309:
        HoldStrike(*this);
        speed.y -= gravity.y;
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            speed.y = gravity.y = 0;
            return;
        }
        AdvanceOrFall(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 5)) {
                if (speed.y < 0) {
                    speed.y = 0;
                }
                gravity.y = -0.2f;
            }
            if (!sequence && !frame_time &&
                (frame == 5 || frame == 7 || frame == 9 || frame == 11)) {
                PlayCommonSound(27);
                collision = kNoContact;
                collision_limit = 1;
            }
            if (EnteredFrame(*this, 13)) {
                gravity.y = 0.5f;
            }
        }
        return;
    case 310:
        UpdateRushContact(*this, 15);
        if (sequence == 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                speed.y = 0;
                position.y = GroundHeight();
                SetAction(kFalling);
                return;
            }
        }
        EndRush(*this);
        return;
    case 320:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (frame >= 5) {
            BrakeForward(*this, 2);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 5)) {
            Swing(*this, 29);
        }
        return;
    case 321:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame > 3) {
            BrakeForward(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            preserve_speed = false;
            speed.x = 16.5f;
        }
        if (EnteredFrame(*this, 6)) {
            speed.x = 0;
        }
        if (EnteredFrame(*this, 6)) {
            PlayCommonSound(29);
        }
        return;
    case 322:
        if (!sequence || sequence == 3) {
            CheckLedge();
        }
        if (sequence < 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(3);
                gravity.y = speed.y = 0;
                position.y = GroundHeight();
            }
        }
        if (sequence == 3) {
            BrakeSlide(*this, 0.8f);
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            PlayCommonSound(29);
            speed.x = 15;
            speed.y = 6;
            gravity.y = 0.9f;
        }
        return;

    case 400:
        CheckLedge();
        if (!input.buttons[1]) {
            charging = false;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        TimedToss(*this, false);
        return;
    case 401:
        CheckLedge();
        if (!input.buttons[1]) {
            charging = false;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence && EnteredFrame(*this, 6)) {
            AimToss(*this, 85, -20, 20, false);
        }
        if (sequence == 1 && EnteredFrame(*this, 3)) {
            AimToss(*this, 85, -20, 20, true);
        }
        return;
    case 402: {
        CheckLedge();
        if (!input.buttons[1]) {
            charging = false;
        }
        if (preserve_speed > 0) {
            BrakeSlide(*this, 0.6f);
        }
        if (Advance()) {
            SetAction(Character::kCrouching);
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kCrouching);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 2) && charging) {
                NextSequence();
                CreateEffect(62, position.x + 28 * direction,
                             position.y + 57, direction, 1);
                return;
            }
            if (EnteredFrame(*this, 3)) {
                Swing(*this, 29);
            }
            if (EnteredFrame(*this, 4)) {
                SpendShot(*this);
                PlayCharacterSound(1);
                GroundImpact(*this, 4);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                speed.x = 10;
            }
            if (EnteredFrame(*this, 2)) {
                Swing(*this, 29);
            }
            if (EnteredFrame(*this, 3)) {
                speed.x = 0;
                PlayCharacterSound(1);
                SpendShot(*this);
                GroundImpact(*this, 7);
                CrouchingBurst(*this);
            }
            BrakeForward(*this, 0.7f);
        }
        return;
    }
    case 404:
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2 && !input.buttons[1]) {
            charging = false;
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            SetSequence(2);
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        TimedToss(*this, true);
        return;
    case 405: {
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2 && !input.buttons[1]) {
            charging = false;
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            SetSequence(2);
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                AimToss(*this, 50, -20.0f, 20.0f, false);
            }
            if (EnteredFrame(*this, 9)) {
                gravity.y = 0.5f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 3)) {
                AimToss(*this, 50, -20.0f, 20.0f, true);
            }
            if (EnteredFrame(*this, 6)) {
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 406: {
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2 && !input.buttons[1]) {
            charging = false;
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            SetSequence(2);
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                AimToss(*this, 50, 30.0f, 45.0f, false);
            }
            if (EnteredFrame(*this, 9)) {
                gravity.y = 0.5f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 3)) {
                AimToss(*this, 50, 20.0f, 60.0f, true);
            }
            if (EnteredFrame(*this, 6)) {
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 408:
        CheckLedge();
        if (frame >= 9) {
            speed.x -= 0.7f;
        } else {
            speed.x -= 0.5f;
            if (speed.x < 10) {
                speed.x = 10;
            }
        }
        if (speed.x < 0) {
            speed.x = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            speed.x = 15;
        }
        if (EnteredFrame(*this, 6)) {
            PlayCommonSound(29);
        }
        if (!frame_time && (frame == 7 || frame == 8 || frame == 9)) {
            collision = kNoContact;
        }
        return;
    case 409:
        speed.y -= gravity.y;
        if (IsLanding()) {
            SetAction(kLand);
            Stop();
            position.y = GroundHeight();
            return;
        }
        AdvanceOrFall(*this);
        return;
    case 410: {
        CheckLedge();
        if (!input.buttons[2]) {
            charging = false;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                FireHeavyShot(*this, 85, 100, 10, 8);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 3)) {
                FireHeavyShot(*this, 85, 100, 10, 8);
            }
        }
        return;
    }
    case 411: {
        CheckLedge();
        if (!input.buttons[2]) {
            charging = false;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                FireHeavyShot(*this, 85, 100, 30, 8);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 3)) {
                FireHeavyShot(*this, 85, 100, 30, 8);
            }
        }
        return;
    }
    case 412:
        CheckLedge();
        if (!input.buttons[2]) {
            charging = false;
        }
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kCrouching);
            return;
        }
        if (!sequence && EnteredFrame(*this, 3)) {
            FireHeavyShot(*this, 18, 88, 10, 17.5f);
        }
        return;
    case 414: {
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2 && !input.buttons[1]) {
            charging = false;
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            SetSequence(2);
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                FireHeavyShot(*this, 50, 100, 10, 8);
            }
            if (EnteredFrame(*this, 9)) {
                gravity.y = 0.5f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 3)) {
                FireHeavyShot(*this, 50, 100, 10, 8);
            }
            if (EnteredFrame(*this, 7)) {
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 415: {
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2 && !input.buttons[1]) {
            charging = false;
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            SetSequence(2);
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                FireHeavyShot(*this, 50, 100, 30, 8);
            }
            if (EnteredFrame(*this, 9)) {
                gravity.y = 0.5f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 3)) {
                FireHeavyShot(*this, 50, 100, 30, 8);
            }
            if (EnteredFrame(*this, 7)) {
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 416: {
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2 && !input.buttons[1]) {
            charging = false;
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            SetSequence(2);
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                FireHeavyShot(*this, 50, 100, 10, 0);
            }
            if (EnteredFrame(*this, 9)) {
                gravity.y = 0.5f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 3)) {
                FireHeavyShot(*this, 50, 100, 10, 0);
            }
            if (EnteredFrame(*this, 7)) {
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 418:
        Rebound(*this);
        return;

    case 500: {
        CheckLedge();
        skill_index = 0;
        if (!input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 3) || EnteredSequence(*this, 4)) {
            SetAction(Character::kIdle);
            return;
        }
        if (sequence == 1) {
            if (action_data[0] >= 14 &&
                (!charging || action_data[0] >= 120)) {
                if (skill_levels[0] <= 1) {
                    NextSequence();
                    return;
                }
                if (skill_levels[0] == 2 || skill_levels[0] == 3) {
                    SetSequence(3);
                    return;
                }
                if (skill_levels[0] >= 4) {
                    SetSequence(4);
                    return;
                }
            }
            if (action_data[0] == 30) {
                MarkCharge(*this, -5, 90);
            }
            ++action_data[0];
        }
        if ((sequence == 2 || sequence == 3 || sequence == 4) &&
            EnteredFrame(*this, 2)) {
            if (action_data[1] == 1) {
                ReleaseSmash(*this, false, true);
            } else {
                ReleaseSmash(*this, false, false);
            }
        }
        return;
    }
    case 501: {
        CheckLedge();
        skill_index = 0;
        if (!input.buttons[2]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 3) || EnteredSequence(*this, 4)) {
            SetAction(Character::kIdle);
            return;
        }
        if (sequence == 1) {
            if (action_data[0] >= 20 &&
                (!charging || action_data[0] >= 120)) {
                NextSequence();
                return;
            }
            if (action_data[0] == 30) {
                MarkCharge(*this, 13, 142);
            }
            ++action_data[0];
        }
        if ((sequence == 2 || sequence == 3 || sequence == 4) &&
            EnteredFrame(*this, 4)) {
            if (action_data[1] == 1) {
                ReleaseSmash(*this, true, true);
            } else {
                ReleaseSmash(*this, true, false);
            }
        }
        return;
    }
    case 505: {
        CheckLedge();
        skill_index = 4;
        if (!input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 2)) {
            float args[4] = { 0, 0, 7, 0.0f };
            Spawn(815, position.x - 10 * direction,
                  position.y + 250, direction, 1, args, 4);
            SpendSpirit(200, 120);
            GainCardGauge(50);
        }
        if (sequence == 1) {
            if (action_data[0] >= 0 && (!charging || action_data[0] >= 180)) {
                NextSequence();
                return;
            }
            ++action_data[0];
        }
        if (sequence == 2) {
            if (EnteredFrame(*this, 2)) {
                action_data[1] = 1;
                float args[3];
                args[2] = 1;
                Scatter(*this, args, false);
            }
        }
        return;
    }
    case 506: {
        CheckLedge();
        skill_index = 4;
        if (!input.buttons[2]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 2)) {
            float args[4] = { 0, 0, 7, 1.0f };
            Spawn(815, position.x - 10 * direction,
                  position.y + 250, direction, 1, args, 4);
            SpendSpirit(200, 120);
            GainCardGauge(50);
        }
        if (sequence == 1) {
            if (action_data[0] >= 0 && (!charging || action_data[0] >= 180)) {
                NextSequence();
                return;
            }
            ++action_data[0];
        }
        if (sequence == 2) {
            if (EnteredFrame(*this, 2)) {
                action_data[1] = 1;
                float args[3];
                args[2] = 1;
                Scatter(*this, args, false);
            }
        }
        return;
    }
    case 507: {
        if (sequence == 3) {
            CheckLedge();
        }
        skill_index = 4;
        if (!input.buttons[1]) {
            charging = 0;
        }
        if (sequence <= 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(3);
            }
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            return;
        }
        if (EnteredSequence(*this, 3)) {
            goto beginFall;
        }
        if (!sequence && EnteredFrame(*this, 2)) {
            float args[4] = { 0, 0, 7, 0.0f };
            Spawn(815, position.x - 10 * direction,
                  position.y + 250, direction, 1, args, 4);
            SpendSpirit(200, 120);
            GainCardGauge(50);
        }
        if (sequence == 1) {
            if (action_data[0] >= 0 && (!charging || action_data[0] >= 180)) {
                NextSequence();
                return;
            }
            ++action_data[0];
        }
        if (sequence == 2) {
            if (EnteredFrame(*this, 2)) {
                action_data[1] = 1;
                float args[3];
                args[2] = 1;
                Scatter(*this, args, false);
                gravity.y = 0.5f;
                speed.x = -6;
                speed.y = 7.5f;
            }
            if (EnteredFrame(*this, 8)) {
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 508: {
        if (sequence == 3) {
            CheckLedge();
        }
        skill_index = 4;
        if (!input.buttons[2]) {
            charging = 0;
        }
        if (sequence <= 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(3);
            }
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            return;
        }
        if (EnteredSequence(*this, 3)) {
            goto beginFall;
        }
        if (!sequence && EnteredFrame(*this, 2)) {
            float args[4] = { 0, 0, 7, 1.0f };
            Spawn(815, position.x - 10 * direction,
                  position.y + 250, direction, 1, args, 4);
            SpendSpirit(200, 120);
            GainCardGauge(50);
        }
        if (sequence == 1) {
            if (action_data[0] >= 0 && (!charging || action_data[0] >= 180)) {
                NextSequence();
                return;
            }
            ++action_data[0];
        }
        if (sequence == 2) {
            if (EnteredFrame(*this, 2)) {
                action_data[1] = 1;
                float args[3];
                args[2] = 1;
                Scatter(*this, args, false);
                gravity.y = 0.5f;
                speed.x = -6;
                speed.y = 7.5f;
            }
            if (EnteredFrame(*this, 8)) {
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 510: {
        skill_index = 8;
        if (!sequence || sequence >= 3) {
            CheckLedge();
        }
        if (sequence == 1 || sequence == 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                if (skill_levels[8] <= 1) {
                    LandBurst(*this, 1);
                    return;
                }
                if (skill_levels[8] <= 3) {
                    LandBurst(*this, 2);
                    return;
                }
                LandBurst(*this, 3);
                return;
            }
        }
        if (!input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            speed.x = 7.5f;
            speed.y = 13.5f;
            gravity.y = 1.25f;
            SpendSpirit(200, 120);
            GainCardGauge(50);
        }
        if (EnteredSequence(*this, 4)) {
            SetAction(kIdle);
            return;
        }
        if (EnteredSequence(*this, 5)) {
            SetAction(kIdle);
            return;
        }
        return;
    }
    case 511: {
        skill_index = 8;
        if (!sequence || sequence >= 3) {
            CheckLedge();
        }
        if (sequence == 1 || sequence == 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                if (skill_levels[8] <= 1) {
                    LandBurst(*this, 1);
                    return;
                }
                if (skill_levels[8] <= 3) {
                    LandBurst(*this, 2);
                    return;
                }
                LandBurst(*this, 3);
                return;
            }
        }
        if (!input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            speed.x = 12.5f;
            speed.y = 15;
            gravity.y = 1.25f;
            SpendSpirit(200, 120);
            GainCardGauge(50);
        }
        if (EnteredSequence(*this, 4)) {
            SetAction(kIdle);
            return;
        }
        if (EnteredSequence(*this, 5)) {
            SetAction(kIdle);
            return;
        }
        return;
    }
    case 512: {
        skill_index = 8;
        if (sequence >= 3) {
            CheckLedge();
        }
        if (sequence == 1 || sequence == 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                if (skill_levels[8] <= 1) {
                    LandBurst(*this, 1);
                    return;
                }
                if (skill_levels[8] <= 3) {
                    LandBurst(*this, 2);
                    return;
                }
                LandBurst(*this, 3);
                return;
            }
        }
        if (!input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            speed.x = 7.5f;
            speed.y = 13.5f;
            gravity.y = 1.25f;
            SpendSpirit(200, 120);
            GainCardGauge(50);
        }
        if (EnteredSequence(*this, 4)) {
            SetAction(kIdle);
            return;
        }
        if (EnteredSequence(*this, 5)) {
            SetAction(kIdle);
            return;
        }
        return;
    }
    case 513: {
        skill_index = 8;
        if (sequence >= 3) {
            CheckLedge();
        }
        if (sequence == 1 || sequence == 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                if (skill_levels[8] <= 1) {
                    LandBurst(*this, 1);
                    return;
                }
                if (skill_levels[8] <= 3) {
                    LandBurst(*this, 2);
                    return;
                }
                LandBurst(*this, 3);
                return;
            }
        }
        if (!input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            speed.x = 12.5f;
            speed.y = 15;
            gravity.y = 1.25f;
            SpendSpirit(200, 120);
            GainCardGauge(50);
        }
        if (EnteredSequence(*this, 4)) {
            SetAction(kIdle);
            return;
        }
        if (EnteredSequence(*this, 5)) {
            SetAction(kIdle);
            return;
        }
        return;
    }
    case 520: {
        const short dive = 3;
        const short first = 4;
        const short last = 5;
        const short recovery = 6;
        if (!sequence || sequence == recovery) {
            CheckLedge();
        }
        skill_index = 1;
        speed.y -= gravity.y;
        if (sequence == first || sequence == last) {
            speed.x += 0.5f;
            if (speed.x > -5) {
                speed.x = -5;
            }
        }
        if (IsLanding()) {
            if (sequence == dive) {
                ReboundBurst(*this, first);
                return;
            }
            if (sequence == first || sequence == last) {
                SetSequence(recovery);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            speed.x = 3.0f;
            speed.y = 12.5f;
            gravity.y = 0.25f;
        }
        if (EnteredSequence(*this, dive)) {
            speed.x = 18;
            speed.y = -18;
            PlayCharacterSound(11);
            SpendSkill(*this);
            collision = AttackObject::kNoContact;
            collision_limit = 1;
        }
        return;
    }
    case 521: {
        const short dive = 3;
        const short first = 4;
        const short last = 5;
        const short recovery = 6;
        if (!sequence || sequence == recovery) {
            CheckLedge();
        }
        skill_index = 1;
        speed.y -= gravity.y;
        if (sequence == first || sequence == last) {
            speed.x += 0.5f;
            if (speed.x > -5) {
                speed.x = -5;
            }
        }
        if (IsLanding()) {
            if (sequence == dive) {
                ReboundBurst(*this, first);
                return;
            }
            if (sequence == first || sequence == last) {
                SetSequence(recovery);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            speed.x = 9.0f;
            speed.y = 17.5f;
            gravity.y = 0.25f;
        }
        if (EnteredSequence(*this, dive)) {
            speed.x = 18;
            speed.y = -18;
            PlayCharacterSound(11);
            SpendSkill(*this);
            collision = AttackObject::kNoContact;
            collision_limit = 1;
        }
        return;
    }
    case 522: {
        const short dive = 2;
        const short first = 3;
        const short last = 4;
        const short recovery = 5;
        if (sequence == recovery) {
            CheckLedge();
        }
        skill_index = 1;
        speed.y -= gravity.y;
        if (sequence == first || sequence == last) {
            speed.x += 0.5f;
            if (speed.x > -5) {
                speed.x = -5;
            }
        }
        if (IsLanding()) {
            if (sequence == dive) {
                ReboundBurst(*this, first);
                return;
            }
            if (sequence == first || sequence == last) {
                SetSequence(recovery);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, dive)) {
            speed.x = 18;
            speed.y = -18;
            PlayCharacterSound(11);
            SpendSkill(*this);
        }
        return;
    }
    case 523: {
        const short dive = 2;
        const short first = 3;
        const short last = 4;
        const short recovery = 5;
        if (sequence == recovery) {
            CheckLedge();
        }
        skill_index = 1;
        speed.y -= gravity.y;
        if (sequence == first || sequence == last) {
            speed.x += 0.5f;
            if (speed.x > -5) {
                speed.x = -5;
            }
        }
        if (IsLanding()) {
            if (sequence == dive) {
                ReboundBurst(*this, first);
                return;
            }
            if (sequence == first || sequence == last) {
                SetSequence(recovery);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, dive)) {
            speed.x = 18;
            speed.y = -18;
            PlayCharacterSound(11);
            SpendSkill(*this);
        }
        return;
    }
    case 525: {
        CheckLedge();
        skill_index = 5;
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 6)) {
            ShakeCamera(8);
            float args[3];
            args[2] = 2;
            Scatter(*this, args, false, 816, 103);
            args[2] = 3;
            Spawn(816, position.x + 103 * direction, position.y,
                  direction, -1, args, 3);
            args[2] = 0;
            const float density = skill_levels[5] + 5.0f;
            float i = 0;
            const double count = density;
            if (0.0f < density) {
                do {
                    args[0] = -static_cast<float>(RandomRange(80)) - 20;
                    args[1] = RandomRange(18) + 7.0f;
                    // The effect tracks the usual layer flag but these fragments
                    // always spawn in front.
                    SelectLayer(*this, args[0]);
                    Spawn(816, position.x + 103 * direction, position.y,
                          direction, 1, args, 3);
                    ++i;
                } while (i < count);
            }
            GroundBurst(*this, 18);
        }
        return;
    }
    case 526: {
        CheckLedge();
        skill_index = 5;
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 6)) {
            ShakeCamera(8);
            float args[3];
            args[2] = 2;
            Scatter(*this, args, false, 816, 103);
            args[2] = 3;
            Spawn(816, position.x + 103 * direction, position.y,
                  direction, -1, args, 3);
            args[2] = 0;
            const float density = skill_levels[5] + 7.0f;
            float i = 0;
            const double count = density;
            if (0.0f < density) {
                do {
                    args[0] = -static_cast<float>(RandomRange(80)) - 20;
                    args[1] = RandomRange(20) + 10.0f;
                    // The effect tracks the usual layer flag but these fragments
                    // always spawn in front.
                    SelectLayer(*this, args[0]);
                    Spawn(816, position.x + 103 * direction, position.y,
                          direction, 1, args, 3);
                    ++i;
                } while (i < count);
            }
            GroundBurst(*this, 18);
        }
        return;
    }
    case 530: {
        CheckLedge();
        skill_index = 9;
        if (!input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence && EnteredFrame(*this, 7)) {
            collision = AttackObject::kHitContact;
            ShakeCamera(8);
            float args[3] = { -80.0f, 25.0f, 0 };
            Spawn(821, position.x + 100 * direction, position.y,
                  direction, 1, args, 3);
            GroundBurst(*this, 23);
        }
        return;
    }
    case 531: {
        CheckLedge();
        skill_index = 9;
        if (!input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence && EnteredFrame(*this, 7)) {
            collision = AttackObject::kHitContact;
            ShakeCamera(8);
            float args[3] = { -70.0f, 35.0f, 0 };
            Spawn(821, position.x + 100 * direction, position.y,
                  direction, 1, args, 3);
            GroundBurst(*this, 23);
        }
        return;
    }
    case 540: {
        CheckLedge();
        skill_index = 2;
        if (!input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                GainCardGauge(50);
                SpendSpirit(200, 120);
                collision = AttackObject::kHitContact;
                float args[3];
                args[2] = 0.0f;
                for (int i = 0; i < skill_levels[2] + 6; ++i) {
                    const float speed = RandomRange(50) * 0.1f;
                    args[0] = speed + 5;
                    args[1] = RandomRange(14) - 7.0f;
                    Spawn(812, position.x + 43 * direction,
                          position.y + 116, direction, 1, args, 3);
                }
                PlayCharacterSound(13);
            }
        }
        return;
    }
    case 541: {
        CheckLedge();
        skill_index = 2;
        if (!input.buttons[2]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                GainCardGauge(50);
                SpendSpirit(200, 120);
                collision = AttackObject::kHitContact;
                float args[3];
                args[2] = 2.0f;
                for (int i = 0; i < skill_levels[2] + 6; ++i) {
                    args[0] = -static_cast<float>(RandomRange(45)) -
                        10;
                    args[1] = static_cast<float>(RandomRange(6) + 6);
                    Spawn(812, position.x + 43 * direction,
                          position.y + 116, direction, 1, args, 3);
                }
                PlayCharacterSound(13);
            }
        }
        return;
    }
    case 542: {
        if (sequence == 1) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                NextSequence();
                return;
            }
        }
        skill_index = 2;
        if (!input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            goto beginFall;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                GainCardGauge(50);
                SpendSpirit(200, 120);
                collision = AttackObject::kHitContact;
                float args[3];
                args[2] = 0.0f;
                for (int i = 0; i < skill_levels[2] + 2; ++i) {
                    const float speed = RandomRange(20) * 0.1f;
                    args[0] = speed + 8;
                    args[1] = RandomRange(14) - 7.0f;
                    Spawn(812, position.x + 43 * direction,
                          position.y + 116, direction, 1, args, 3);
                }
                PlayCharacterSound(13);
            }
            if (EnteredFrame(*this, 9)) {
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 543: {
        if (sequence == 1) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                NextSequence();
                return;
            }
        }
        skill_index = 2;
        if (!input.buttons[2]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            goto beginFall;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                GainCardGauge(50);
                SpendSpirit(200, 120);
                collision = AttackObject::kHitContact;
                float args[3];
                args[2] = 2.0f;
                for (int i = 0; i < skill_levels[2] + 2; ++i) {
                    args[0] = -static_cast<float>(RandomRange(15)) -
                        30;
                    args[1] = static_cast<float>(RandomRange(3) + 6);
                    Spawn(812, position.x + 43 * direction,
                          position.y + 116, direction, 1, args, 3);
                }
                PlayCharacterSound(13);
            }
            if (EnteredFrame(*this, 9)) {
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 545:
    case 547: {
        mist_active = true;
        skill_index = 6;
        if (!input.buttons[1]) {
            charging = 0;
        }
        if (sequence >= 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetAction(Character::kLand);
                Stop();
                position.y = GroundHeight();
                return;
            }
        }
        AdvanceOrFall(*this);
        if (!sequence) {
            EnterMist(*this, false);
        }
        if (sequence == 1) {
            Puff(*this, false);
            ++action_data[1];
            if (!action_data[0]) {
                ExpandMist(action_values[0], action_values[1]);
                action_values[1] -= 0.75f;
                if (action_values[1] <= 0) {
                    action_values[1] = 0;
                    action_data[0] = 1;
                }
            }
            if (action_data[0] == 1) {
                action_values[1] += 0.15f;
                action_values[0] -= action_values[1];
                if (!charging || sequence_time >= (skill_levels[6] + 2) * 20) {
                    ExitMist(*this, false);
                    return;
                }
            }
            SteerMist(*this, false);
        }
        if (sequence == 2 && sequence_time >= action_data[1]) {
            NextSequence();
        }
        return;
    }
    case 546:
    case 548: {
        mist_active = true;
        skill_index = 6;
        if (!input.buttons[2]) {
            charging = 0;
        }
        if (sequence >= 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetAction(Character::kLand);
                Stop();
                position.y = GroundHeight();
                return;
            }
        }
        AdvanceOrFall(*this);
        if (!sequence) {
            EnterMist(*this, true);
        }
        if (sequence == 1) {
            Puff(*this, true);
            ++action_data[1];
            if (!action_data[0]) {
                ExpandMist(action_values[0], action_values[1]);
                action_values[1] -= 0.75f;
                if (action_values[1] <= 0) {
                    action_values[1] = 0;
                    action_data[0] = 1;
                }
            }
            if (action_data[0] == 1) {
                action_values[1] += 0.15f;
                action_values[0] -= action_values[1];
                if (!charging || sequence_time >= (skill_levels[6] + 2) * 20) {
                    ExitMist(*this, true);
                    return;
                }
            }
            SteerMist(*this, true);
        }
        if (sequence == 2 && sequence_time >= action_data[1]) {
            NextSequence();
        }
        return;
    }
    case 550: {
        skill_index = 10;
        if (!input.buttons[1]) {
            charging = 0;
        }
        CheckLedge();
        if (action_data[0] > 0 &&
            action_data[1] < 2 + (skill_levels[10] >= 3)) {
            if (action_data[0] % 5 == 1) {
                ++action_data[1];
                PlayCharacterSound(26);
                float args[3] = { 20.0f - RandomRange(40), 5, 0 };
                Spawn(822,
                      position.x + attack_frame->effect_x * direction,
                      position.y - attack_frame->effect_y,
                      direction, 1, args, 3);
            }
            ++action_data[0];
        }
        AdvanceOrFall(*this);
        if (!sequence && EnteredFrame(*this, 6)) {
            GainCardGauge(50);
            SpendSpirit(200, 120);
            action_values[2] = static_cast<float>(RandomRange(45));
            collision = AttackObject::kHitContact;
            action_data[0] = 1;
        }
        return;
    }
    case 551: {
        skill_index = 10;
        if (!input.buttons[1]) {
            charging = 0;
        }
        CheckLedge();
        if (action_data[0] > 0 &&
            action_data[1] < 4 + (skill_levels[10] >= 3)) {
            if (action_data[0] % 5 == 1) {
                ++action_data[1];
                PlayCharacterSound(26);
                float args[3] = { 20.0f - RandomRange(40), 5, 0 };
                Spawn(822,
                      position.x + attack_frame->effect_x * direction,
                      position.y - attack_frame->effect_y,
                      direction, 1, args, 3);
            }
            ++action_data[0];
        }
        AdvanceOrFall(*this);
        if (!sequence && EnteredFrame(*this, 6)) {
            GainCardGauge(50);
            SpendSpirit(200, 120);
            action_values[2] = static_cast<float>(RandomRange(45));
            collision = AttackObject::kHitContact;
            action_data[0] = 1;
        }
        return;
    }
    case 560: {
        CheckLedge();
        skill_index = 3;
        if (!input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                ThrowOrb(*this, 7.0f, false, false);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 3)) {
            ThrowOrb(*this, 7.0f, false, true);
        }
        return;
    }
    case 561: {
        CheckLedge();
        skill_index = 3;
        if (!input.buttons[2]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                ThrowOrb(*this, 15.0f, false, false);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 3)) {
            ThrowOrb(*this, 15.0f, false, true);
        }
        return;
    }
    case 562: {
        if (sequence == 5) {
            CheckLedge();
        }
        skill_index = 3;
        speed.y -= gravity.y;
        if (position.y + speed.y <= GroundHeight() &&
            speed.y < 0 && sequence < 5) {
            SetSequence(5);
            gravity.y = 0;
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        if (sequence < 2 && !input.buttons[2]) {
            charging = 0;
        }
        if (action_data[0] > 0 && (sequence == 2 || sequence == 3)) {
            if (action_data[0] % 4 == 1) {
                GainCardGauge(10);
                collision = AttackObject::kHitContact;
                action_data[2] = -static_cast<short>(Atan2(
                    opponent->position.y - position.y,
                    (opponent->position.x - position.x) * direction));
                if (action_data[2] < -10) {
                    action_data[2] = -10;
                }
                if (action_data[2] > 10) {
                    action_data[2] = 10;
                }
                PlayCharacterSound(9);
                // Both paths through this mode check use the same pattern.
                if (action_data[4] == 1) {
                    EmitBarrageShot(*this);
                } else {
                    EmitBarrageShot(*this);
                }
            }
            ++action_data[0];
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 5)) {
            // All five aerial skills have already advanced their animation. On entering
            // the recovery sequence, change action before testing any attack frames.
beginFall:
            SetAction(kFalling);
        } else {
            if (sequence == 1 && sequence_time > 4 &&
                (!charging || sequence_time > 25)) {
                NextSequence();
            }
            if (EnteredSequence(*this, 1)) {
                if (charging == 1) {
                    CreateEffect(62, position.x - 23 * direction,
                                 position.y + 107, direction, 1);
                }
                float args[3] = { 0, 0, 4 };
                Spawn(808, position.x - 23 * direction,
                      position.y + 107, direction, 1, args, 3);
            }
            if (sequence == 2 && frame == 2 && !frame_time) {
                action_data[0] = 1;
                SpendSpirit(200, 120);
            }
            if (sequence == 3 && ((sequence_time > 10 && !charging) ||
                                  sequence_time > 25)) {
                NextSequence();
            }
            if (sequence == 4 && EnteredFrame(*this, 5)) {
                gravity.y = 0.6f;
            }
        }
        return;
    }
    case 565: {
        CheckLedge();
        skill_index = 7;
        if (!input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4) && charging) {
                ChargeFlash(*this, 40, 70);
                return;
            }
            if (EnteredFrame(*this, 6)) {
                ThrowOrb(*this, 7.0f, true, false);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 3)) {
            ThrowOrb(*this, 7.0f, true, true);
        }
        return;
    }
    case 566: {
        CheckLedge();
        skill_index = 7;
        if (!input.buttons[2]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4) && charging) {
                ChargeFlash(*this, 40, 70);
                return;
            }
            if (EnteredFrame(*this, 6)) {
                ThrowOrb(*this, 15.0f, true, false);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 3)) {
            ThrowOrb(*this, 15.0f, true, true);
        }
        return;
    }
    case 570: {
        skill_index = 11;
        switch (sequence) {
        case 1:
            if (sequence_time % 20 == 0) {
                DrawVortex(*this);
            }
            if (collision == AttackObject::kHitContact ||
                collision == AttackObject::kArmoredHit) {
                StartThrow(*this, 3);
                return;
            }
            break;
        case 4:
        case 5:
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                SetSequence(6);
                position.y = GroundHeight();
                opponent->SetAction(107);
                HoldOpponent(*this, 21, 140, 180);
                return;
            }
            break;
        case 7:
        case 8:
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                SetAction(Character::kLand);
                Stop();
                return;
            }
            break;
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence && frame == 4 &&
            frame_time >= (2 * (8 - skill_levels[11]))) {
            NextFrame();
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SpendSkill(*this);
            PlayCharacterSound(15);
            float args[3] = { 0, 7.0f + skill_levels[11], 0 };
            Spawn(823, position.x, position.y + 100,
                  direction, -1, args, 3);
        }
        if (sequence == 1) {
            // The original still samples the enemy's floor on this check.
            if (opponent->position.y <= opponent->GroundHeight()) {
                collision_limit = 1;
            } else {
                collision_limit = 1;
            }
            if (sequence_time >= 40) {
                NextSequence();
                return;
            }
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(Character::kIdle);
            return;
        }
        if (sequence == 3) {
            switch (frame) {
            case 0:
                HoldOpponent(*this, 70, 0, 0);
                opponent->SetAction(100);
                break;
            case 1:
                HoldOpponent(*this, 48, 120, 0);
                opponent->SetAction(107);
                break;
            }
        }
        if (sequence == 4) {
            opponent->direction = direction;
            ThrowCamera(*this, true);
            opponent->position.x = position.x +
                (speed.x + 45) * direction;
            opponent->position.y = position.y + 120 + speed.y;
            opponent->SetAction(107);
        }
        if (sequence == 5) {
            ThrowCamera(*this, true);
            RotateOpponent(*this, true);
        }
        if (sequence == 6) {
            ThrowCamera(*this, true);
            if (EnteredFrame(*this, 2)) {
                ThrowImpact(*this);
            }
            switch (frame) {
            case 0:
                opponent->SetAction(107);
                HoldOpponent(*this, 21, 140, 180);
                break;
            case 1:
                opponent->SetAction(107);
                HoldOpponent(*this, 85, 85, 120);
                opponent->direction = -direction;
                break;
            }
        }
        if (EnteredSequence(*this, 4)) {
            speed.x = 2;
            speed.y = 25;
            gravity.y = 0.85f;
        }
        if (EnteredSequence(*this, 7)) {
            speed.x = -10;
            speed.y = 7;
            gravity.y = 0.5f;
            ThrowCamera(*this, false);
            opponent->hit_stop = 0;
        }
        return;
    }
    case 571: {
        skill_index = 11;
        switch (sequence) {
        case 1:
            if (sequence_time % 20 == 0) {
                DrawVortex(*this);
            }
            if (collision == AttackObject::kHitContact ||
                collision == AttackObject::kArmoredHit) {
                StartThrow(*this, 3);
                return;
            }
            break;
        case 4:
        case 5:
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                SetSequence(6);
                position.y = GroundHeight();
                opponent->SetAction(107);
                HoldOpponent(*this, 21, 140, 180);
                return;
            }
            break;
        case 7:
        case 8:
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                SetAction(Character::kLand);
                Stop();
                return;
            }
            break;
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence && frame == 4 &&
            frame_time >= (27 - 2 * skill_levels[11])) {
            NextFrame();
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SpendSkill(*this);
            PlayCharacterSound(15);
            float args[3] = { 0, 9 + 1.25f * skill_levels[11], 0 };
            Spawn(823, position.x, position.y + 100,
                  direction, -1, args, 3);
        }
        if (sequence == 1) {
            // The original still samples the enemy's floor on this check.
            if (opponent->position.y <= opponent->GroundHeight()) {
                collision_limit = 1;
            } else {
                collision_limit = 1;
            }
            if (sequence_time >= 40) {
                NextSequence();
                return;
            }
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(Character::kIdle);
            return;
        }
        if (sequence == 3) {
            switch (frame) {
            case 0:
                HoldOpponent(*this, 70, 0, 0);
                opponent->SetAction(100);
                break;
            case 1:
                HoldOpponent(*this, 48, 120, 0);
                opponent->SetAction(107);
                break;
            }
        }
        if (sequence == 4) {
            opponent->direction = direction;
            ThrowCamera(*this, true);
            opponent->position.x = position.x +
                (speed.x + 45) * direction;
            opponent->position.y = position.y + 120 + speed.y;
            opponent->SetAction(107);
        }
        if (sequence == 5) {
            ThrowCamera(*this, true);
            RotateOpponent(*this, true);
        }
        if (sequence == 6) {
            ThrowCamera(*this, true);
            if (EnteredFrame(*this, 2)) {
                ThrowImpact(*this);
            }
            switch (frame) {
            case 0:
                opponent->SetAction(107);
                HoldOpponent(*this, 21, 140, 180);
                break;
            case 1:
                opponent->SetAction(107);
                HoldOpponent(*this, 85, 85, 120);
                opponent->direction = -direction;
                break;
            }
        }
        if (EnteredSequence(*this, 4)) {
            speed.x = 2;
            speed.y = 25;
            gravity.y = 0.85f;
        }
        if (EnteredSequence(*this, 7)) {
            speed.x = -10;
            speed.y = 7;
            gravity.y = 0.5f;
            ThrowCamera(*this, false);
            opponent->hit_stop = 0;
        }
        return;
    }
    case 599:
        TraceGround(*this);
        return;

    case 600: {
        if (!sequence || sequence == 5) {
            CheckLedge();
        }
        SetSpellBackground(5, 2);
        if (sequence == 2) {
            speed.y -= 0.4f;
            if (speed.y < 1) {
                speed.y = 1;
            }
            if (++action_data[0] >= 60) {
                NextSequence();
                return;
            }
        }
        if (sequence == 3 || sequence == 4) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(5);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            FloatLaunch(*this);
        }
        if (sequence == 3 && EnteredFrame(*this, 2)) {
            speed.y = 6;
            speed.x = -8;
            gravity.y = 0.5f;
        }
        return;
    }
    case 601: {
        if (sequence <= 2) {
            CheckLedge();
        }
        SetSpellBackground(5, 2);
        if (sequence == 2) {
            if (collision == AttackObject::kHitContact) {
                Capture(*this, false);
                return;
            }
            if (CheckLedge()) {
                opponent->knockback.x = 0;
                opponent->knockback.y = 0;
                opponent->SetAction(53);
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 3)) {
            SetAction(Character::kIdle);
        }
        if (!sequence && EnteredFrame(*this, 4)) {
            CastWithTimeStop(*this, 50, 160);
        }
        if (sequence == 3) {
            if (EnteredFrame(*this, 2)) {
                ShakeCamera(5);
                opponent->position.x = position.x + 470 * direction;
                float args[3] = { 0, 0, 0 };
                Spawn(851, position.x, position.y,
                      direction, 1, args, 3);
                PlayCharacterSound(55);
            }
            if (EnteredFrame(*this, 3)) {
                opponent->position.x = position.x + 450 * direction;
            }
            if (EnteredFrame(*this, 4)) {
                opponent->position.x = position.x + 400 * direction;
            }
            if (EnteredFrame(*this, 5)) {
                opponent->position.x = position.x + 330 * direction;
            }
            if (EnteredFrame(*this, 6)) {
                ReleaseCapture(*this, false);
            }
        }
        return;
    }
    case 602: {
        if (frame == 19) {
            CheckLedge();
        }
        SetSpellBackground(5, 2);
        if (EnteredSequence(*this, 0)) {
            CastWithTimeStop(*this, 20, 50);
        }
        if (frame >= 6 && frame <= 17) {
            center.x = 0;
            center.y = 0;
            scale.y = scale.x = 2 - action_values[0];
            action_values[0] *= 0.75f;
        }
        if (frame == 18) {
            scale.x -= 0.1f;
            if (scale.x < 1) {
                scale.x = 1;
            }
            scale.y = scale.x;
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 6)) {
            float args[3] = { 0, 0, 0 };
            Spawn(852, position.x, position.y, direction, -1, args, 3);
            for (float i = 0; i < 8; ++i) {
                args[0] = i * 45 - 20 + RandomRange(40);
                args[1] = 30;
                args[2] = 1;
                SelectLayer(*this, args[0]);
                Spawn(811, position.x + 40 * direction, position.y,
                      direction, action_data[0], args, 3);
            }
            PlayCharacterSound(53);
        }
        if (EnteredFrame(*this, 18)) {
            PlayCharacterSound(54);
        }
        if (EnteredFrame(*this, 19)) {
            scale.y = scale.x = 1;
        }
        return;
    }
    case 603: {
        if (!sequence || sequence == 7) {
            CheckLedge();
        }
        SetSpellBackground(5, 2);
        if (sequence == 1 || sequence == 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(7);
                position.y = GroundHeight();
                speed.y = 0;
                gravity.y = 0;
                return;
            }
            if (sequence == 2 && (collision == AttackObject::kHitContact ||
                                  collision == AttackObject::kArmoredHit)) {
                Stop();
                NextSequence();
                opponent->Stop();
                opponent->SetAction(107);
                CarryOpponent(*this);
                return;
            }
        }
        if (sequence == 3) {
            speed.y -= gravity.y;
            if (speed.y < 1) {
                speed.y = 1;
            }
            ThrowCamera(*this, true);
            CarryOpponent(*this);
        }
        if (sequence == 4) {
            ThrowCamera(*this, true);
            if (action_data[0] >= 120) {
                NextSequence();
                return;
            }
            ++action_data[0];
            opponent->direction = direction;
        }
        if (sequence == 5 && frame >= 4) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(7);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        if (sequence == 6) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Land(*this);
                return;
            }
        }
        if (sequence == 7) {
            BrakeForward(*this, 0.75f);
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 3)) {
            CastWithTimeStop(*this, 0, 100);
        }
        if (sequence == 3 && EnteredFrame(*this, 2)) {
            speed.y = 12.5f;
            gravity.y = 0.5f;
        }
        if (sequence == 4) {
            RotateOpponent(*this, false);
        }
        if (sequence == 5) {
            if (EnteredFrame(*this, 2)) {
                LaunchOpponent(*this);
            }
            if (EnteredFrame(*this, 4)) {
                gravity.y = 0.5f;
            }
            switch (frame) {
            case 0:
                HoldOpponent(*this, 21, 140, 180, false);
                break;
            case 1:
                HoldOpponent(*this, 85, 85, 120, false);
                opponent->direction = -direction;
                break;
            }
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = 10;
            speed.y = 10;
            gravity.y = 0.6f;
        }
        if (EnteredSequence(*this, 4)) {
            PlayCharacterSound(50);
            float args[3] = { 0, 0, 0 };
            Spawn(853, position.x + 20 * direction,
                  position.y + 50, direction, 1, args, 3);
        }
        return;
    }
    case 604: {
        if (sequence <= 2) {
            CheckLedge();
        }
        SetSpellBackground(5, 2);
        if (sequence == 2) {
            if (collision == AttackObject::kHitContact) {
                Capture(*this, true);
                return;
            }
            if (CheckLedge()) {
                opponent->knockback.x = 0;
                opponent->knockback.y = 0;
                opponent->SetAction(53);
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 3)) {
            SetAction(Character::kIdle);
        }
        if (!sequence && EnteredFrame(*this, 4)) {
            CastWithTimeStop(*this, 50, 160);
        }
        if (sequence == 3) {
            if (EnteredFrame(*this, 2)) {
                ShakeCamera(5);
                opponent->position.x = position.x + 470 * direction;
                float args[3] = { 0, 0, 0 };
                Spawn(854, position.x, position.y,
                      direction, 1, args, 3);
                PlayCharacterSound(55);
            }
            if (frame == 2 && sequence_time % 4 == 0) {
                float args[3] = { 0, 0, 1 };
                Spawn(854, opponent->position.x, opponent->position.y + 100,
                      direction, 1, args, 3);
            }
            if (EnteredFrame(*this, 3)) {
                opponent->position.x = position.x + 450 * direction;
            }
            if (EnteredFrame(*this, 4)) {
                opponent->position.x = position.x + 400 * direction;
            }
            if (EnteredFrame(*this, 5)) {
                opponent->position.x = position.x + 330 * direction;
            }
            if (EnteredFrame(*this, 6)) {
                ReleaseCapture(*this, true);
            }
        }
        return;
    }
    case 605:
        SetSpellBackground(5, 2);
        switch (sequence) {
        case 0:
            if (EnteredSequence(*this, 0)) {
                SetTimeStop(40);
                SpellFlash(*this, 20, 50);
                AdvanceWeather();
                UseCard(0, 0, 60);
                ReduceCardWeather();
            }
            GrowGiant(*this);
            if (frame == 3 && !frame_time) {
                GiantHit(*this);
            }
            break;
        default:
            break;
        case 1:
            speed.x = 0;
            if (position.y >= GroundHeight() + 10) {
                Stop();
                SetSequence(5);
                return;
            }
            position.y = GroundHeight();
            if (giant_time <= 0) {
                GiantTimeout(*this);
                return;
            }
            if (input.vertical > 0) {
                if (((released[0] > 0 && released[0] < 3) ||
                     input.buttons[0] == 2 || buffered.buttons[0] > 0) ||
                    ((released[1] > 0 && released[1] < 3) ||
                     input.buttons[1] == 2 || buffered.buttons[1] > 0) ||
                    ((released[2] > 0 && released[2] < 3) ||
                     input.buttons[2] == 2 || buffered.buttons[2] > 0)) {
                    giant_time -= 45;
                    SetSequence(15);
                    return;
                }
            } else {
                if (((released[0] > 0 && released[0] < 3) ||
                     input.buttons[0] == 2 || buffered.buttons[0] > 0)) {
                    giant_time -= 45;
                    SetSequence(7);
                    return;
                }
                if (((released[1] > 0 && released[1] < 3) ||
                     input.buttons[1] == 2 || buffered.buttons[1] > 0)) {
                    giant_time -= 45;
                    SetSequence(8);
                    return;
                }
                if (((released[2] > 0 && released[2] < 3) ||
                     input.buttons[2] == 2 || buffered.buttons[2] > 0)) {
                    giant_time -= 45;
                    SetSequence(9);
                    return;
                }
            }
            if (input.horizontal > 0) {
                direction = 1;
                speed.x = 4;
                SetSequence(2);
                return;
            }
            if (input.horizontal < 0) {
                direction = -1;
                speed.x = 4;
                SetSequence(2);
                return;
            }
            if (input.vertical < 0) {
                GiantJump(*this);
                return;
            }
            break;
        case 2:
            speed.x = 0;
            if (position.y >= GroundHeight() + 10) {
                speed.y = 0;
                SetSequence(5);
                return;
            }
            position.y = GroundHeight();
            if (giant_time == 0) {
                GiantTimeout(*this);
                return;
            }
            if (EnteredFrame(*this, 6)) {
                collision = AttackObject::kNoContact;
                collision_limit = 1;
            }
            if (((released[0] > 0 && released[0] < 3) ||
                 input.buttons[0] == 2 || buffered.buttons[0] > 0)) {
                GiantAttack(*this, 7);
                return;
            }
            if (((released[1] > 0 && released[1] < 3) ||
                 input.buttons[1] == 2 || buffered.buttons[1] > 0)) {
                GiantAttack(*this, 8);
                return;
            }
            if (((released[2] > 0 && released[2] < 3) ||
                 input.buttons[2] == 2 || buffered.buttons[2] > 0)) {
                GiantAttack(*this, 9);
                return;
            }
            if (!input.horizontal) {
                speed.x = 0;
                SetSequence(1);
                return;
            }
            if (input.horizontal > 0) {
                direction = 1;
                speed.x = 4;
            }
            if (input.horizontal < 0) {
                direction = -1;
                speed.x = 4;
            }
            if (input.vertical < 0) {
                action_values[0] = 0;
                speed.x = 0;
                speed.y = 0;
                if (input.horizontal) {
                    action_values[0] = 1;
                    if (input.horizontal > 0) {
                        direction = 1;
                    }
                    if (input.horizontal < 0) {
                        direction = -1;
                    }
                }
                SetSequence(3);
                return;
            }
            break;
        case 4:
        case 5:
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(6);
                PlayCharacterSound(56);
                ShakeCamera(4);
                GiantBurst(*this, 0);
                return;
            }
            if (((released[0] > 0 && released[0] < 3) ||
                 input.buttons[0] == 2 || buffered.buttons[0] > 0)) {
                GiantAttack(*this, 10);
                return;
            }
            if (((released[1] > 0 && released[1] < 3) ||
                 input.buttons[1] == 2 || buffered.buttons[1] > 0)) {
                GiantAttack(*this, 12);
                speed.y = 5;
                gravity.y = 0.45f;
                return;
            }
            if (((released[2] > 0 && released[2] < 3) ||
                 input.buttons[2] == 2 || buffered.buttons[2] > 0)) {
                GiantAttack(*this, 16);
                return;
            }
            break;
        case 6:
            if (position.y >= GroundHeight() + 10) {
                Stop();
                SetSequence(5);
                return;
            }
            break;
        case 7:
            if (position.y >= GroundHeight() + 10) {
                Stop();
                SetSequence(5);
                return;
            }
            break;
        case 8:
            if (position.y >= GroundHeight() + 10) {
                Stop();
                SetSequence(5);
                return;
            }
            break;
        case 9:
            if (position.y >= GroundHeight() + 10) {
                Stop();
                SetSequence(5);
                return;
            }
            break;
        case 11:
            if (position.y >= GroundHeight() + 10) {
                Stop();
                SetSequence(5);
                return;
            }
            break;
        case 12:
            GiantSlam(*this);
            break;
        case 13:
            if (position.y >= GroundHeight() + 10) {
                Stop();
                SetSequence(5);
                return;
            }
            break;
        case 14:
            if (!frame) {
                scale.x -= 0.03f;
                if (scale.x < 0.333f) {
                    scale.y = scale.x = 0.333f;
                    NextFrame();
                    return;
                }
                scale.y = scale.x;
            }
            break;
        case 10:
        case 16:
        case 17:
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(11);
                return;
            }
            break;
        }
        if (Advance()) {
            SetSequence(1);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            scale.y = scale.x = 1;
        }
        if (EnteredSequence(*this, 4)) {
            GiantLeap(*this);
        }
        if (EndGiantAttack(*this)) {
            return;
        }
        if (EnteredSequence(*this, 15)) {
            SetAction(Character::kIdle);
            scale.y = scale.x = 1;
        }
        if (EnteredSequence(*this, 16)) {
            SetSequence(1);
            return;
        }
        GiantFrames(*this);
        return;
    case 606: {
        SetSpellBackground(5, 2);
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 2)) {
                CastWithTimeStop(*this, -20, 135);
            }
            if (EnteredFrame(*this, 7)) {
                ReleaseVortex(*this);
            }
        }
        return;
    }
    case 607: {
        CheckLedge();
        SetSpellBackground(5, 2);
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 3)) {
                CastWithTimeStop(*this, -50, 130);
            }
            if (EnteredFrame(*this, 7)) {
                ShakeCamera(8);
                float args[3] = { -82, 30, 0 };
                Spawn(857, position.x + 100 * direction, position.y,
                      direction, 1, args, 3);
                CreateEffect(127, position.x, position.y, direction, -1);
                PlayCharacterSound(59);
                args[2] = 1;
                for (float i = 0; i < 10; ++i) {
                    args[0] = i * 36 + RandomRange(20);
                    args[1] = RandomRange(8) + 30.0f;
                    SelectLayer(*this, args[0]);
                    Spawn(811, position.x + 100 * direction, position.y,
                          direction, action_data[0], args, 3);
                }
            }
        }
        return;
    }
    case 608: {
        if (!sequence || sequence == 1) {
            CheckLedge();
        }
        SetSpellBackground(5, 2);
        if (sequence >= 3 && sequence <= 11) {
            ThrowCamera(*this, true);
        }
        switch (sequence) {
        case 0:
            if (collision == AttackObject::kHitContact ||
                collision == AttackObject::kArmoredHit) {
                StartThrow(*this, 2);
                return;
            }
            break;
        case 3:
        case 4:
            speed.y -= gravity.y;
            if (IsLanding()) {
                opponent->direction = -direction;
                Stop();
                SetSequence(5);
                ShakeCamera(10);
                position.y = GroundHeight();
                HoldOpponent(*this, 10, 120, 0);
                opponent->SetAction(109);
                return;
            }
            break;
        case 6:
        case 7:
            speed.y -= gravity.y;
            if (IsLanding()) {
                opponent->direction = -direction;
                Stop();
                SetSequence(8);
                ShakeCamera(10);
                position.y = GroundHeight();
                HoldOpponent(*this, 10, 120, 0);
                opponent->SetAction(109);
                return;
            }
            break;
        case 9:
        case 10:
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                SetSequence(11);
                position.y = GroundHeight();
                opponent->SetAction(107);
                HoldOpponent(*this, 21, 140, 180);
                return;
            }
            break;
        case 12:
        case 13:
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                SetAction(Character::kLand);
                Stop();
                return;
            }
            break;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 2)) {
            SetAction(Character::kIdle);
            return;
        }
        if (EnteredSequence(*this, 12)) {
            speed.x = -10;
            speed.y = 12.5f;
            gravity.y = 0.5f;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 3)) {
                CastWithTimeStop(*this, 0, 100);
            }
            if (EnteredFrame(*this, 7)) {
                if (opponent->position.y == opponent->GroundHeight()) {
                    collision_limit = 1;
                } else {
                    collision_limit = 0;
                }
            }
        }
        if (sequence == 2) {
            switch (frame) {
            case 0:
                HoldOpponent(*this, 70, 0, 0);
                opponent->SetAction(100);
                break;
            case 1:
                HoldOpponent(*this, 48, 120, 0);
                opponent->SetAction(107);
                break;
            }
        }
        if (sequence == 3) {
            RiseWithOpponent(*this);
        }
        if (sequence == 4) {
            DropWithOpponent(*this);
        }
        if (sequence == 5) {
            BounceFrames(*this, false);
        }
        if (sequence == 6) {
            RiseWithOpponent(*this);
        }
        if (sequence == 7) {
            DropWithOpponent(*this);
        }
        if (sequence == 8) {
            BounceFrames(*this, true);
        }
        if (sequence == 9) {
            opponent->direction = direction;
            ThrowCamera(*this, true);
            CarryOpponent(*this);
            opponent->SetAction(107);
        }
        if (sequence == 10) {
            RotateOpponent(*this, true);
        }
        if (sequence == 11) {
            if (EnteredFrame(*this, 2)) {
                FinishThrow(*this);
            }
            switch (frame) {
            case 0:
                opponent->SetAction(107);
                HoldOpponent(*this, 21, 140, 180);
                break;
            case 1:
                opponent->SetAction(107);
                HoldOpponent(*this, 85, 85, 120);
                opponent->direction = -direction;
                break;
            }
        }
        if (EnteredSequence(*this, 3)) {
            speed.x = 2;
            speed.y = 11;
            gravity.y = 0.75f;
        }
        if (EnteredSequence(*this, 6)) {
            speed.x = 2;
            speed.y = 25;
            gravity.y = 1.25f;
        }
        if (EnteredSequence(*this, 9)) {
            speed.x = 2;
            speed.y = 60;
            gravity.y = 1.75f;
        }
        if (EnteredSequence(*this, 12)) {
            ThrowCamera(*this, false);
            opponent->hit_stop = 0;
        }
        return;
    }
    case 612: {
        CheckLedge();
        SetSpellBackground(5, 2);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetTimeStop(40);
            PlayCommonSound(23);
            CreateEffect(115,
                         position.x + direction * attack_frame->effect_x,
                         position.y - attack_frame->effect_y, direction, 1);
            SpendSpellCard(*this);
        }
        if (sequence == 1 && sequence_time >= 40) {
            speed.x = 10;
            NextSequence();
            return;
        }
        if (sequence == 2) {
            if (EnteredFrame(*this, 2)) {
                SwingRing(*this, 12, 30, 10, 4);
            }
            if (EnteredFrame(*this, 6)) {
                PlayCharacterSound(53);
            }
            if (frame >= 3) {
                BrakeForward(*this, 0.5f);
            }
            if (frame >= 6) {
                GrowSwing(*this, 0.1f, 2);
            }
        }
        if (EnteredSequence(*this, 3)) {
            scale.y = scale.x = 1;
            GiantHit(*this);
        }
        if (sequence == 3) {
            if (EnteredFrame(*this, 1)) {
                speed.x = 12;
            }
            if (EnteredFrame(*this, 3)) {
                SwingRing(*this, 18, 20, 10, 10);
            }
            if (EnteredFrame(*this, 7)) {
                PlayCharacterSound(53);
            }
            if (frame >= 4) {
                BrakeForward(*this, 0.5f);
            }
            if (frame >= 7) {
                GrowSwing(*this, 0.05f, 1.5f);
            }
        }
        if (EnteredSequence(*this, 4)) {
            scale.y = scale.x = 1;
            GiantHit(*this);
        }
        if (sequence == 4) {
            if (EnteredFrame(*this, 1)) {
                speed.x = 12;
            }
            if (EnteredFrame(*this, 3)) {
                SwingRing(*this, 20, 18, 20, 4);
            }
            if (frame >= 4) {
                BrakeForward(*this, 0.5f);
            }
        }
        if (EnteredSequence(*this, 5)) {
            PlayCharacterSound(54);
        }
        if (sequence == 5 && !frame) {
            scale.x -= 0.05f;
            if (scale.x < 0.33f) {
                scale.y = scale.x = 1;
                NextFrame();
                return;
            }
            scale.y = scale.x;
        }
        return;
    }
    case 650:
        SetSpellBackground(5, 2);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(600);
            SetSequence(1);
            FloatLaunch(*this);
        }
        return;
    case 695:
        SystemCard(*this, 4);
        return;
    case 696:
        CheckLedge();
        speed.x -= 0.5f;
        if (speed.x < 0) {
            speed.x = 0;
            preserve_speed = 0;
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 6)) {
            PlayCommonSound(29);
            preserve_speed = 0;
        }
        return;

    case 707: {
        if (speed.x > 12) {
            speed.x -= 0.5f;
            if (speed.x < 12) {
                speed.x = 12;
            }
        }
        if (Advance()) {
            SetAction(Character::kStoryIdle);
            return;
        }
        if (!sequence && EnteredFrame(*this, 3)) {
            speed.x = 15;
            CreateEffect(125, position.x + 80 * direction,
                         position.y + 80, direction, 1);
            CreateEffect(126, position.x, position.y + 80,
                         direction, 1);
            PlayCommonSound(31);
        }
        if (sequence == 1) {
            DashTrail(*this, false);
            if (sequence_time > 30) {
                NextSequence();
                return;
            }
        }
        if (sequence == 2) {
            BrakeForward(*this, 0.5f);
        }
        return;
    }
    case 708: {
        if (sequence == 2) {
            speed.x += 2;
            if (speed.x > 0) {
                speed.x = 0;
            }
        }
        if (!IsGrounded()) {
            DashTrail(*this, true);
            speed.y -= 0.5f;
            if (position.y + speed.y <= GroundHeight() &&
                speed.y < 0) {
                speed.y = 0;
                position.y = GroundHeight();
                SetSequence(2);
                return;
            }
        }
        if (Advance()) {
            SetAction(Character::kStoryIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = -14;
            speed.y = 4;
            CreateEffect(125, position.x, position.y + 80,
                         -direction, 1);
            CreateEffect(126, position.x, position.y + 80,
                         -direction, 1);
            PlayCommonSound(31);
        }
        return;
    }
    case 710: {
        if (Advance()) {
            SetAction(Character::kStoryIdle);
            return;
        }
        if (sequence == 1) {
            if (sequence_time % 10 == 0) {
                ShakeCamera(4);
            }
            switch (g_Difficulty) {
            case 2:
            case 3:
                if (sequence_time >= 240) {
                    NextSequence();
                    return;
                }
                break;
            case 1:
                if (sequence_time >= 180) {
                    NextSequence();
                    return;
                }
                break;
            case 0:
                if (sequence_time >= 120) {
                    NextSequence();
                    return;
                }
                break;
            }
        }
        if (EnteredSequence(*this, 1)) {
            PlayCharacterSound(15);
            float args[3] = { 0, 0, 0 };
            Spawn(900, position.x, position.y + 100,
                  direction, -1, args, 3);
        }
        return;
    }
    case 711: {
        if (Advance()) {
            SetAction(Character::kStoryIdle);
            return;
        }
        if (sequence == 1) {
            if (sequence_time % 10 == 0) {
                ShakeCamera(4);
            }
            switch (g_Difficulty) {
            case 2:
            case 3:
                if (sequence_time >= 240) {
                    NextSequence();
                    return;
                }
                break;
            case 1:
                if (sequence_time >= 180) {
                    NextSequence();
                    return;
                }
                break;
            case 0:
                if (sequence_time >= 120) {
                    NextSequence();
                    return;
                }
                break;
            }
        }
        if (EnteredSequence(*this, 1)) {
            PlayCharacterSound(25);
            float args[3] = { 0, 0, 0 };
            Spawn(901, position.x, position.y + 100,
                  direction, -1, args, 3);
        }
        return;
    }
    case 720: {
        CheckLedge();
        story::AdvanceStory(*this);
        if (!sequence_time && !frame_time && !frame && sequence == 1) {
            SetAction(Character::kIdle);
            return;
        }
        if (sequence) {
            return;
        }
        if (!frame_time && frame == 7) {
            ShakeCamera(10);
            float args[3];
            switch (g_Difficulty) {
            case 3:
                StoryWave(*this, args, 200, true);
                break;
            case 2:
                StoryWave(*this, args, 121, true);
                break;
            case 1:
                StoryWave(*this, args, 81, false);
                break;
            case 0:
                StoryWave(*this, args, 41, false);
                break;
            }
            PlayCharacterSound(59);
        }
        return;
    }
    case 730: {
        switch (sequence) {
        case 0:
            GrowGiant(*this);
            break;
        case 1:
            speed.x = 0;
            if (position.y >= GroundHeight() + 10) {
                Stop();
                SetSequence(5);
                return;
            }
            position.y = GroundHeight();
            if (((released[0] > 0 && released[0] < 3) ||
                 input.buttons[0] == 2 || buffered.buttons[0] > 0)) {
                SetSequence(7);
                return;
            }
            if (((released[1] > 0 && released[1] < 3) ||
                 input.buttons[1] == 2 || buffered.buttons[1] > 0)) {
                SetSequence(8);
                return;
            }
            if (((released[2] > 0 && released[2] < 3) ||
                 input.buttons[2] == 2 || buffered.buttons[2] > 0)) {
                SetSequence(9);
                return;
            }
            if (counters[4] == 3) {
                TurnKeepingSpeed();
                speed.x = 4;
                SetSequence(2);
                return;
            }
            if (input.vertical < 0) {
                GiantJump(*this);
                return;
            }
            break;
        case 2:
            StoryGiantWalk(*this);
            break;
        case 4:
        case 5:
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(6);
                PlayCharacterSound(58);
                ShakeCamera(10);
                collision = AttackObject::kNoContact;
                collision_limit = 1;
                GiantBurst(*this, 0, false, 920);
                return;
            }
            break;
        case 6:
            if (position.y >= GroundHeight() + 10) {
                Stop();
                SetSequence(5);
                return;
            }
            break;
        case 7:
            if (position.y >= GroundHeight() + 10) {
                Stop();
                SetSequence(5);
                return;
            }
            break;
        case 8:
            if (position.y >= GroundHeight() + 10) {
                Stop();
                SetSequence(5);
                return;
            }
            break;
        case 9:
            if (position.y >= GroundHeight() + 10) {
                Stop();
                SetSequence(5);
                return;
            }
            break;
        case 10:
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(11);
                return;
            }
            break;
        case 11:
            if (position.y >= GroundHeight() + 10) {
                Stop();
                SetSequence(5);
                return;
            }
            break;
        case 12:
            GiantSlam(*this, 920);
            break;
        case 13:
            if (position.y >= GroundHeight() + 10) {
                Stop();
                SetSequence(5);
                return;
            }
            break;
        case 14:
            if (!frame) {
                scale.x -= 0.03f;
                if (scale.x < 0.333f) {
                    scale.y = scale.x = 0.333f;
                    NextFrame();
                    return;
                }
                scale.y = scale.x;
            }
            break;
        }
        if (Advance()) {
            SetAction(Character::kStoryIdle);
            scale.y = scale.x = 1;
        }
        if (EnteredSequence(*this, 1)) {
            scale.y = scale.x = 1;
        }
        if (EnteredSequence(*this, 4)) {
            StoryGiantLeap(*this);
        }
        if (EndGiantAttack(*this)) {
            return;
        }
        switch (sequence) {
        case 0:
            if (EnteredFrame(*this, 6)) {
                GiantStart(*this, 920);
            }
            if (EnteredFrame(*this, 16)) {
                scale.y = scale.x = 1;
            }
            break;
        case 2:
            if (EnteredFrame(*this, 2)) {
                collision = AttackObject::kNoContact;
                collision_limit = 1;
            }
            if (EnteredFrame(*this, 3)) {
                GiantStep(*this, 920);
            }
            if (EnteredFrame(*this, 6)) {
                collision = AttackObject::kNoContact;
                collision_limit = 1;
            }
            if (EnteredFrame(*this, 7)) {
                GiantStep(*this, 920);
            }
            break;
        case 7:
            if (EnteredFrame(*this, 10)) {
                StoryGiantShots(*this, false);
            }
            break;
        case 8:
            if (EnteredFrame(*this, 6)) {
                GiantStrike(*this, 310, 58);
            }
            break;
        case 9:
            if (EnteredFrame(*this, 7)) {
                StoryGiantShots(*this, true);
            }
            break;
        case 10:
            if (EnteredFrame(*this, 4)) {
                GiantHit(*this);
                PlayCharacterSound(57);
            }
            break;
        }
        return;
    }
    case 740: {
        if (sequence >= 2 && sequence <= 4) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(5);
                Stop();
                position.y = GroundHeight();
                return;
            }
        }
        if (sequence == 1) {
            defense_scale = 0.2f;
            if (sequence_time % 6 == 0) {
                Surround(*this);
            }
            if (action_values[0] > 0) {
                speed.y = action_values[0];
                action_values[0] *= 0.95f;
                if (action_values[0] <= 0.1f) {
                    action_values[0] = 0;
                    speed.y = 0;
                }
            }
            // A ten-tick hover separates the initial ascent from the pursuit.
            if (action_values[0] == 0 && ++action_data[0] >= 10) {
                action_values[0] = -1;
                collision_limit = 1;
                action_values[2] = TargetAngle(*this);
                action_data[0] = 0;
            }
            if (action_values[0] == -1) {
                if (++action_data[0] <= 600) {
                    suika_update::TrackOpponent(*this);
                } else {
                    collision_limit = 0;
                    action_values[1] -= 0.2f;
                    action_values[3] += 0.05f;
                    if (action_values[1] < 0) {
                        action_values[1] = 0;
                    }
                    if (action_data[0] >= 690) {
                        ExpelMist(*this);
                        channels.alpha = 255;
                        speed.y = 15;
                        gravity.y = 0.2f;
                        NextSequence();
                        return;
                    }
                }
                SetVelocity(action_values[2], action_values[1]);
                speed.y += action_values[3];
            }
        }
        // The recovery sequence applies gravity a second time in the same tick.
        if (sequence >= 2 && sequence <= 4) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                SetSequence(5);
                position.y = GroundHeight();
                return;
            }
        }
        story::AdvanceStory(*this);
        if (EnteredSequence(*this, 1)) {
            action_values[0] = 25;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 3)) {
                ExpelMist(*this);
                PlayCharacterSound(19);
            }
            if (frame >= 2) {
                Puff(*this, true);
                if (frame == 3) {
                    if (channels.alpha >= 15) {
                        channels.alpha -= 15;
                    } else {
                        channels.alpha = 0;
                    }
                }
            }
        }
        return;
    }
    case 750: {
        if (sequence == 1) {
            speed.y -= gravity.y;
            if (speed.y <= 0) {
                speed.y = 0;
                gravity.y = 0;
                SetAction(751);
                return;
            }
        }
        story::AdvanceStory(*this);
        if (EnteredSequence(*this, 1)) {
            speed.x = 0;
            speed.y = 15;
            gravity.y = 0.5f;
        }
        return;
    }
    case 751: {
        story::AdvanceStory(*this);
        if (sequence == 0) {
            if (!frame_time && frame == 2) {
                float args[3];
                switch (g_Difficulty) {
                case 3:
                    SummonFinale(*this, args, 9);
                    break;
                case 2:
                    SummonFinale(*this, args, 8);
                    break;
                case 1:
                    SummonFinale(*this, args, 7);
                    break;
                case 0:
                    SummonFinale(*this, args, 7);
                    break;
                }
            }
        }
        if (sequence == 1 && PullOpponent(*this)) {
            return;
        }
        if (sequence == 2) {
            if (!frame_time && frame == 2) {
                TurnKeepingSpeed();
                action_data[1] = 1;
                float args[3];
                args[2] = 1;
                Scatter(*this, args, false);
            }
            if (EnteredFrame(*this, 9)) {
                gravity.y = 0.2f;
            }
        }
        if (sequence == 2 || sequence == 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(4);
            }
        }
        return;
    }
    case 770:
        story::ShowCard(*this, 4);
        return;
    case 795:
        Descend(*this);
        return;
    case 797:
        if (!sequence && sequence_time >= 0) {
            NextSequence();
            return;
        }
        if (sequence == 1) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                position.y = GroundHeight();
                Stop();
                for (float i = 0; i < 10; ++i) {
                    float args[3] = { i * 36 - 20 + RandomRange(40), RandomRange(8) + 30.0f, 1 };
                    SelectLayer(*this, args[0]);
                    Spawn(811, position.x + 40 * direction,
                          position.y, direction, action_data[0], args, 3);
                }
                return;
            }
        }
        if ((!sequence || sequence == 1) &&
            sequence_time % 5 == 0) {
            EntryMist(*this);
        }
        if (sequence == 3 && action_data[2] == 1) {
            NextSequence();
            return;
        }
        if (Advance()) {
            SetAction(kIdle);
        }
        return;
    case 798:
        if (!sequence && sequence_time >= 0) {
            NextSequence();
            return;
        }
        if (sequence == 1) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                PlayCommonSound(30);
                SetSequence(2);
                position.y = GroundHeight();
                Stop();
                for (float i = 0; i < 10; ++i) {
                    float args[3] = { i * 36 - 20 + RandomRange(40), RandomRange(8) + 30.0f, 1 };
                    SelectLayer(*this, args[0]);
                    Spawn(811, position.x + 40 * direction,
                          position.y, direction, action_data[0], args, 3);
                }
                return;
            }
        }
        if ((!sequence || sequence == 1) &&
            sequence_time % 4 == 0) {
            EntryMist(*this);
        }
        if (sequence == 3 && action_data[2] == 1) {
            NextSequence();
            return;
        }
        if (Advance()) {
            SetAction(kStoryIdle);
        }
        return;

    default:
        UpdateCommonAction();
        return;
    }
    Advance();
    return;

    // Only transition animations that wrapped to frame zero change stance.
changeStance:
    if (toCrouch) {
        SetAction(kCrouching);
    } else {
        SetAction(kIdle);
    }
}

#pragma inline_depth()
