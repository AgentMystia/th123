#include "fighters/patchouli.h"

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/flight_recovery.h"
#include "fighters/flight_update.h"
#include "fighters/patchouli_shots.h"
#include "fighters/patchouli_skills.h"
#include "fighters/patchouli_spells.h"
#include "fighters/patchouli_story.h"
#include "fighters/patchouli_update.h"
#include "fighters/spell_update.h"
#include "fighters/story_motion.h"

void Patchouli::Update() {
    using namespace action_update;
    using namespace patchouli_update;

    center_x = 0;
    center_y = 103;
    if (control_mode == kStoryOpponent) {
        StoryDefense(*this);
    }
    UpdateArmor(*this);
    UpdateSpells(*this);
    UpdatePush(*this);
    GuardEffect(*this, 57, 94, 60, 100);
    UpdateOrbits(*this);
    if (hit_stop || opponent->time_stop) {
        return;
    }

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
            SetAction(kCrouching);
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
            SetAction(kIdle);
        }
        return;
    case kWalkForward:
        CheckLedge();
        SetHorizontalSpeed(4);
        break;
    case kWalkBack:
        CheckLedge();
        SetHorizontalSpeed(-4);
        break;
    case kJump:
        JumpWithApex(*this, 0);
        return;
    case kJumpForward:
        JumpWithApex(*this, 3);
        return;
    case kJumpBack:
        JumpWithApex(*this, -4);
        return;
    case kFalling:
        if (gravity.y == 0) {
            gravity.y = 0.6f;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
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
        CheckLedge();
        if (FinishWakeup(*this)) {
            return;
        }
        if (EnteredFrame(*this, 6)) {
            FaceAfterWakeup(*this);
        }
        if (EnteredFrame(*this, 6)) {
            speed.x = 0;
        }
        return;
    case 198:
        CheckLedge();
        if (FinishWakeup(*this)) {
            return;
        }
        if (EnteredFrame(*this, 6)) {
            FaceAfterWakeup(*this);
        }
        if (EnteredFrame(*this, 6)) {
            speed.x = 0;
        }
        return;
    case kLastWakeup:
        CheckLedge();
        if (FinishWakeup(*this)) {
            return;
        }
        if (EnteredFrame(*this, 5)) {
            FaceAfterWakeup(*this);
        }
        return;

    case kDashForward:
        CheckLedge();
        preserve_speed = true;
        Advance();
        if (sequence == 1) {
            DashDust(*this, false);
            if (input.vertical < 0) {
                if (direction * input.horizontal > 0) {
                    SetAction(212);
                } else {
                    SetAction(211);
                }
                return;
            }
            ++action_data[0];
            if ((direction * input.horizontal <= 0 && action_data[0] >= 5) ||
                action_data[0] >= 60) {
                SetAction(kDashStop);
                return;
            }
        }
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(8.5f);
            DashBurst(*this, 80, 80);
        }
        return;
    case kDashBack:
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence == 2) {
            speed.x += 2;
            if (speed.x > 0) {
                speed.x = 0;
            }
        }
        if (!IsGrounded()) {
            DashDust(*this, true);
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(2);
                return;
            }
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence && frame == 1 && !frame_time) {
            SetHorizontalSpeed(-10);
            speed.y = 3;
            gravity.y = 0.3f;
            BackDashBurst(*this, 80);
        }
        return;
    case kAirDashForward:
        if (EndAirDash(*this)) {
            return;
        }
        if (sequence == 1 || sequence == 2) {
            DashDust(*this, false);
        }
        Advance();
        if (!sequence && EnteredFrame(*this, 2)) {
            AirDash(*this, false, false);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;
    case kAirDashBack:
        if (EndAirDash(*this)) {
            return;
        }
        if (sequence < 3) {
            DashDust(*this, true);
        }
        Advance();
        if (!sequence && EnteredFrame(*this, 1)) {
            AirDash(*this, true, false);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;
    case kDashStop:
        CheckLedge();
        BrakeSlide(*this, 0.5f);
        if (Advance()) {
            SetAction(kIdle);
            preserve_speed = false;
        }
        return;
    case kJumpCancel:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 0, 19, 0.6f);
        return;
    case kJumpCancelForward:
        HighJumpOrLand(*this, 8.5f, 15, 0.6f);
        return;
    case kJumpCancelBack:
        HighJumpOrLand(*this, -8.5f, 15, 0.6f);
        return;
    case 211:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 3, 19, 0.6f);
        return;
    case 212:
        HighJumpOrLand(*this, 8.5f, 15, 0.6f);
        return;
    case kFlight:
        if (!flight_update::AdvancePose(*this)) {
            return;
        }
        if (sequence == 9 || sequence == 10 || sequence == 11) {
            speed.y -= gravity.y;
        }
        if (sequence > 0 && sequence < 9) {
            flight_update::Steer(*this, 4, 5, true);
            SpendFlightSpirit(*this, 1);

            // The return trip has a narrower threshold to prevent flicker.
            if (sequence == 1 || sequence == 2) {
                if (action_values[1] > 60 || action_values[1] < -60) {
                    SetSequence(3);
                    return;
                }
            }
            if (sequence == 4 || sequence == 5) {
                if (action_values[1] <= 45 && action_values[1] >= -45) {
                    SetSequence(1);
                    return;
                }
                if (action_values[1] >= 135 || action_values[1] <= -135) {
                    SetSequence(6);
                    return;
                }
            }
            if (sequence == 6 || sequence == 7) {
                if (action_values[1] < 120 && action_values[1] > -120) {
                    SetSequence(8);
                    return;
                }
            }
            // Preserve both release checks in the original flight transition.
            if (((!input.buttons[3] && action_data[3] > 10) || spirit <= 0) &&
                flight_update::Released(*this, 10)) {
                flight_update::RecoverFlight(*this);
                return;
            }
        }
        if (IsLanding()) {
            position.y = GroundHeight();
            speed.y = 0;
            gravity.y = 0;
            if (sequence < 9) {
                Reset();
                SetAction(215);
            } else {
                SetAction(kLand);
                Stop();
            }
        }
        return;
    case 215:
        CheckLedge();
        if (speed.x > 0) {
            speed.x -= 0.5f;
            if (speed.x < 0) {
                speed.x = 0;
            }
        }
        if (speed.x < 0) {
            speed.x += 0.5f;
            if (speed.x > 0) {
                speed.x = 0;
            }
        }
        AdvanceOrIdle(*this);
        return;
    case 217:
        if (!flight_update::AdvanceFlight(*this)) {
            return;
        }
        action_data[1] = static_cast<short>(Atan2(
            opponent->position.y + 100 - position.y,
            (opponent->position.x - position.x) * direction));
        if (sequence == 5 || sequence == 6) {
            speed.y -= gravity.y;
        }
        if (sequence > 0 && sequence < 5) {
            flight_update::Steer(*this, 1, 3);
            action_values[0] += 0.3f;
            if (action_values[0] > 9) {
                action_values[0] = 9;
            }
            SpendFlightSpirit(*this, 60);
            flight_update::OrientSprite(*this);
            if (((!input.buttons[3] && action_data[3] > 20) || spirit <= 0) &&
                flight_update::Released(*this, 20)) {
                flight_update::BeginRecovery(*this);
                return;
            }
        }
        flight_update::LandFlight(*this);
        return;
    case kEscapeDown:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 0, 19, 0.6f);
        return;
    case 221:
        HighJumpOrLand(*this, 8.5f, 15, 0.6f);
        return;
    case kEscapeDownBack:
        HighJumpOrLand(*this, -8.5f, 15, 0.6f);
        return;
    case kEscapeForward:
        CheckLedge();
        preserve_speed = true;
        Advance();
        if (sequence == 1) {
            DashDust(*this, false);
            ++action_data[0];
            if ((direction * input.horizontal <= 0 && action_data[0] >= 15) ||
                action_data[0] >= 60) {
                SetAction(kDashStop);
                return;
            }
        }
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(6);
            DashBurst(*this, 80, 80);
        }
        return;
    case kEscapeBack:
        Backstep(*this);
        return;
    case kEscapeAirBack:
        if (sequence >= 1 && EndAirDash(*this)) {
            return;
        }
        if (sequence >= 2) {
            DashDust(*this, true);
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            AirDash(*this, true, true);
        }
        return;
    case kEscapeAirForward:
        if (EndAirDash(*this)) {
            return;
        }
        if (sequence == 1) {
            DashDust(*this, false);
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            action_data[0] = 0;
            AirDash(*this, false, true);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;

    // Close-range and aerial attacks
    case 300:
    case 330:
        StartStrike(*this);
        return;
    case 301:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (preserve_speed) {
            BrakeSlide(*this, 0.5f);
        }
        if (!input.buttons[0]) {
            charging = false;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 3)) {
                if (charging == 1) {
                    NextSequence();
                    CreateEffect(62, position.x - 15 * direction, position.y + 130, direction, 1);
                    return;
                }
                float shot[] = {0, 0, 0};
                Spawn(848, position.x, position.y, direction, 1, shot, 3);
            }
            if (EnteredFrame(*this, 5)) {
                PlayCommonSound(27);
                preserve_speed = false;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                float shot[] = {0, 0, 1};
                Spawn(848, position.x, position.y, direction, 1, shot, 3);
            }
            if (EnteredFrame(*this, 2)) {
                PlayCommonSound(27);
                preserve_speed = false;
            }
        }
        return;
    case 302:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (!input.buttons[0]) {
            charging = false;
        }
        BrakeForward(*this, 0.5f);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                if (charging == 1) {
                    NextSequence();
                    CreateEffect(62, position.x - 65 * direction, position.y + 165, direction, 1);
                    return;
                }
                speed.x = 10;
            }
            if (EnteredFrame(*this, 6)) {
                PlayCommonSound(29);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                speed.x = 13;
            }
            if (EnteredFrame(*this, 3)) {
                PlayCommonSound(29);
                float particle[3];
                StrikeRing(*this, particle, 77, 12);
            }
        }
        return;
    case 303:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (preserve_speed > 0) {
            BrakeSlide(*this, 0.6f);
        }
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(27);
        }
        return;
    case 304:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (!input.buttons[0]) {
            charging = false;
        }
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kCrouching);
            return;
        }
        if (!sequence) {
            if (speed.x > 0) {
                BrakeForward(*this, 0.75f);
            }
            if (EnteredFrame(*this, 3)) {
                if (charging == 1) {
                    NextSequence();
                    CreateEffect(62, position.x, position.y + 50, direction, 1);
                    return;
                }
                speed.x = 12;
                PlayCommonSound(29);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 2)) {
                speed.x = 15;
                PlayCommonSound(29);
            }
            if (EnteredFrame(*this, 4)) {
                speed.x = 0;
            }
            if (frame >= 2 && frame <= 7) {
                speed.x -= 0.5f;
                if (speed.x < 10) {
                    speed.x = 10;
                }
                if (sequence_time % 10 == 0) {
                    float particle[3];
                    StrikeRing(*this, particle, 77, 10);
                }
            }
            if (frame >= 8) {
                BrakeForward(*this, 0.3f);
            }
        }
        return;
    case 305:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame >= 5) {
            BrakeForward(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(29);
        }
        return;
    case 306:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        ReopenContact(*this, 2);
        AdvanceOrFall(*this);
        if (EnteredFrame(*this, 1)) {
            PlayCommonSound(27);
        }
        if (EnteredFrame(*this, 2)) {
            float shot[] = {0, 0, 6};
            Spawn(848, position.x + 63 * direction, position.y + 53, direction, 1, shot, 3);
        }
        return;
    case 307:
        if (!input.buttons[0]) {
            charging = false;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            if (frame >= 12) {
                Land(*this);
                return;
            }
            speed.y = 0;
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 5)) {
                PlayCharacterSound(18);
                float shot[] = {-10, 20, 5};
                Spawn(848, position.x + 96 * direction, position.y + 127, direction, 1, shot, 3);
            }
            if (EnteredFrame(*this, 12)) {
                gravity.y = 0.6f;
            }
        }
        return;
    case 308:
        if (!input.buttons[0]) {
            charging = false;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 3) && charging == 1) {
                NextSequence();
                CreateEffect(62, position.x + 20 * direction, position.y + 105, direction, 1);
                return;
            }
            if (EnteredFrame(*this, 3)) {
                PlayCommonSound(28);
                float shot[] = {0, 0, 7};
                Spawn(848, position.x + 40 * direction, position.y + 47, direction, 1, shot, 3);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 1)) {
            PlayCommonSound(28);
            speed.x = -4;
            speed.y = 8;
            gravity.y = 0.5f;
            float shot[] = {0, 1, 7};
            Spawn(848, position.x + 40 * direction, position.y + 47, direction, 1, shot, 3);
        }
        return;
    case 309:
        if (!input.buttons[0]) {
            charging = false;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (!sequence && EnteredFrame(*this, 4)) {
            PlayCharacterSound(18);
            speed.x *= 0.5f;
            speed.y = 3;
            gravity.y = 0;
            float shot[] = {-85, 20, 12};
            Spawn(848, position.x + 34 * direction, position.y + 122, direction, 1, shot, 3);
        }
        if (sequence == 1 && sequence_time >= 30) {
            NextSequence();
            gravity.y = 0.5f;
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
        if (Advance()) {
            SetAction(kFalling);
        }
        return;
    case 320:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        BrakeForward(*this, 0.5f);
        ReopenContact(*this, 5);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            PlayCommonSound(28);
            speed.x = 12.5f;
            preserve_speed = false;
        }
        if (EnteredFrame(*this, 5)) {
            float shot[] = {0, 0, 9};
            Spawn(848, position.x + 122 * direction, position.y + 133, direction, 1, shot, 3);
        }
        return;
    case 321:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame <= 6) {
            BrakeForward(*this, 0.5f);
        } else {
            speed.x += 0.5f;
            if (speed.x > 0) {
                speed.x = 0;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 6)) {
            PlayCommonSound(29);
            float shot[] = {0, 0, 10};
            Spawn(848, position.x + 101 * direction, position.y + 111, direction, 1, shot, 3);
            StrikeRing(*this, shot, 101, 12);
        }
        if (EnteredFrame(*this, 7)) {
            speed.x -= 10;
            preserve_speed = false;
        }
        return;
    case 322:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame > 5) {
            BrakeForward(*this, 3);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            speed.x = 15;
            float shot[] = {0, 0, 0};
            Spawn(819, position.x, position.y, direction, 1, shot, 3);
        }
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(29);
            preserve_speed = false;
        }
        return;

    // Ranged attacks
    case 400:
        PrepareSpread(*this, false);
        Spread(*this, 63, 117, 12, false);
        if (AdvanceSpread(*this, false)) {
            return;
        }
        if (!sequence && EnteredFrame(*this, 4)) {
            if (charging == 1) {
                CreateEffect(62, position.x - 12 * direction, position.y + 100, direction, 1);
                NextSequence();
                return;
            }
            BeginSpread(*this, -15, 15);
        }
        if (sequence == 1 && EnteredFrame(*this, 1)) {
            BeginSpread(*this, -15, 15);
        }
        return;
    case 401:
        PrepareSpread(*this, false);
        Spread(*this, 100, 136, 12, false);
        if (AdvanceSpread(*this, false)) {
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4) && ChargeSpread(*this, -24, 102)) {
                return;
            }
            if (EnteredFrame(*this, 5)) {
                BeginSpread(*this, -50, -30);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 2)) {
            BeginSpread(*this, -50, -30);
        }
        return;
    case 402:
        PrepareSpread(*this, false);
        Spread(*this, 103, 63, 14, false);
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kCrouching);
            return;
        }
        if (!sequence && EnteredFrame(*this, 4)) {
            if (ChargeSpread(*this, 55, 132)) {
                return;
            }
            BeginSpread(*this, -10, 10);
        }
        if (sequence == 1 && EnteredFrame(*this, 1)) {
            BeginSpread(*this, -10, 10);
        }
        return;
    case 404:
        PrepareSpread(*this, true);
        Spread(*this, 70, 115, 12, true);
        if (AdvanceSpread(*this, true)) {
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                if (ChargeSpread(*this, 40, 190)) {
                    return;
                }
                BeginSpread(*this, -15, 15);
            }
            if (EnteredFrame(*this, 13)) {
                gravity.y = 0.6f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                BeginSpread(*this, -10, 10);
            }
            if (EnteredFrame(*this, 10)) {
                gravity.y = 0.6f;
            }
        }
        return;
    case 406:
        PrepareSpread(*this, true);
        Spread(*this, 50, 70, 12, true);
        if (AdvanceSpread(*this, true)) {
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4) && ChargeSpread(*this, 40, 190)) {
                return;
            }
            if (EnteredFrame(*this, 5)) {
                BeginSpread(*this, 35, 65);
            }
            if (EnteredFrame(*this, 11)) {
                gravity.y = 0.6f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 2)) {
                BeginSpread(*this, 35, 65);
            }
            if (EnteredFrame(*this, 8)) {
                gravity.y = 0.6f;
            }
        }
        return;
    case 407:
        PrepareSpread(*this, false);
        Fan(*this, 63, 117);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence && EnteredFrame(*this, 4)) {
            if (ChargeSpread(*this, -12, 100)) {
                return;
            }
            BeginFan(*this, false);
        }
        if (sequence == 1 && EnteredFrame(*this, 1)) {
            BeginFan(*this, false);
        }
        return;
    case 408:
        if (CheckAttackTransition(true)) {
            return;
        }
        CheckLedge();
        if (frame >= 7) {
            BrakeForward(*this, 0.5f);
        }
        ReopenContact(*this, 5);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            PlayCommonSound(28);
            float shot[] = {-30, 20, 8};
            Spawn(848, position.x + 96 * direction, position.y + 127, direction, 1, shot, 3);
        }
        return;
    case 409:
        PrepareSpread(*this, true);
        Fan(*this, 70, 115);
        if (AdvanceSpread(*this, true)) {
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                if (ChargeSpread(*this, 40, 190)) {
                    return;
                }
                BeginFan(*this, true);
            }
            if (EnteredFrame(*this, 13)) {
                gravity.y = 0.6f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                BeginFan(*this, true);
            }
            if (EnteredFrame(*this, 10)) {
                gravity.y = 0.6f;
            }
        }
        return;
    case 410:
        CheckLedge();
        if (sequence < 2 && !input.buttons[2]) {
            charging = false;
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 5)) {
            collision = kHitContact;
            GainCardGauge(50);
            PlayCharacterSound(1);
            float shot[3];
            shot[1] = 5;
            shot[2] = 0;
            SpendSpirit(200, 48);
            for (int angle = 0; angle < 315; angle += 45) {
                shot[0] = angle;
                Spawn(801, position.x + 100 * direction, position.y + 140, direction, 1, shot, 3);
            }
            shot[2] = 2;
            Spawn(801, position.x + 100 * direction, position.y + 140, direction, 1, shot, 3);
        }
        return;
    case 411:
        CheckLedge();
        if (!input.buttons[2]) {
            charging = false;
        }
        PairedShots(*this, 63, 117);
        if (AdvanceSpread(*this, false)) {
            return;
        }
        if (!sequence && EnteredFrame(*this, 4)) {
            if (ChargeSpread(*this, -12, 100)) {
                return;
            }
            BeginPair(*this, false);
        }
        if (sequence == 1 && EnteredFrame(*this, 1)) {
            BeginPair(*this, false);
        }
        return;
    case 412:
        CheckLedge();
        if (!input.buttons[2]) {
            charging = false;
        }
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (!sequence && frame == 5 && !frame_time) {
            PlayCharacterSound(7);
            float shot[] = {10, 15, 12};
            collision = kHitContact;
            SpendSpirit(200, 48);
            GainCardGauge(50);
            Spawn(801, position.x + 100 * direction, position.y + 56, direction, 1, shot, 3);
        }
        return;
    case 414:
        if (AirShotLanding(*this, 1)) {
            return;
        }
        if (sequence < 2 && !input.buttons[2]) {
            charging = false;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredFrame(*this, 5)) {
            collision = kHitContact;
            SpendSpirit(200, 48);
            GainCardGauge(50);
            PlayCharacterSound(1);
            FireRing(*this, 0, 45, 315, 5, 0, 100, 140);
        }
        if (EnteredFrame(*this, 15)) {
            gravity.y = 0.6f;
        }
        return;
    case 415:
        if (AirShotLanding(*this, 2)) {
            return;
        }
        if (!input.buttons[2]) {
            charging = false;
        }
        PairedShots(*this, 70, 115);
        if (AdvanceSpread(*this, true)) {
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                if (ChargeSpread(*this, -12, 100)) {
                    return;
                }
                BeginPair(*this, true);
            }
            if (EnteredFrame(*this, 13)) {
                gravity.y = 0.6f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                BeginPair(*this, true);
            }
            if (EnteredFrame(*this, 10)) {
                gravity.y = 0.6f;
            }
        }
        return;
    case 416:
        if (sequence == 1) {
            CheckLedge();
        }
        if (!sequence) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(1);
                Stop();
                position.y = GroundHeight();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence && EnteredFrame(*this, 3)) {
            PlayCharacterSound(1);
            speed.x = -4;
            speed.y = 8;
            gravity.y = 0.5f;
            collision = kHitContact;
            SpendSpirit(200, 48);
            GainCardGauge(50);
            FireRing(*this, 25, 15, 100, 20, 5, 40, 45);
        }
        return;
    case 418:
        if (CheckAttackTransition(true)) {
            return;
        }
        CheckLedge();
        BrakeForward(*this, 0.2f);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            float shot[] = {0, 0, 0};
            Spawn(848, position.x, position.y, direction, 1, shot, 3);
        }
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(29);
            preserve_speed = false;
        }
        return;

    // Skills
    case 500:
        CastGroundFlame(*this, 1, 15);
        return;
    case 501:
        CastGroundFlame(*this, 2, 25);
        return;
    case 502:
        CastAirFlame(*this, 1, 45, 60);
        return;
    case 503:
        CastAirFlame(*this, 1, 25, 45);
        return;
    case 505:
        skill_index = 5;
        CheckLedge();
        FlameStream(*this, 1, false);
        return;
    case 506:
        skill_index = 5;
        CheckLedge();
        FlameStream(*this, 2, false);
        return;
    case 507:
        skill_index = 5;
        if (sequence == 3) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(3);
                return;
            }
        }
        FlameStream(*this, 1, true);
        return;
    case 508:
        skill_index = 5;
        if (sequence == 3) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(3);
                return;
            }
        }
        FlameStream(*this, 2, true);
        return;
    case 510:
        CastFlameWheel(*this, false);
        return;
    case 511:
        CastFlameWheel(*this, true);
        return;
    case 520:
        GroundColumn(*this, false);
        return;
    case 521:
        GroundColumn(*this, true);
        return;
    case 525:
        CheckLedge();
        IceShot(*this, false, 5, 62, 118);
        return;
    case 526:
        CheckLedge();
        IceShot(*this, false, 13, 62, 118);
        return;
    case 527:
        if (sequence == 1) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(1);
                return;
            }
        }
        IceShot(*this, true, 5, 71, 115);
        return;
    case 528:
        if (sequence == 1) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(1);
                return;
            }
        }
        IceShot(*this, true, 13, 62, 118);
        return;
    case 530:
        CheckLedge();
        IceStream(*this, false, 10);
        return;
    case 531:
        CheckLedge();
        IceStream(*this, false, -10);
        return;
    case 532:
        if (sequence == 1) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                NextSequence();
                return;
            }
        }
        IceStream(*this, true, 10);
        return;
    case 533:
        if (sequence == 1) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                NextSequence();
                return;
            }
        }
        IceStream(*this, true, -10);
        return;
    case 540:
        WindLift(*this, 1, 200, 7, 14.5f);
        return;
    case 541:
        WindLift(*this, 2, 500, 12.5f, 18.5f);
        return;
    case 545:
        CheckLedge();
        if (!WindShield(*this, 1, false)) {
            return;
        }
        if (sequence == 3) {
            if (skill_levels[7] >= 4 && frame_time >= 2) {
                if (frame == 4) {
                    SetAction(kIdle);
                    return;
                }
                AdvanceShield(*this, 1, false);
                return;
            }
            if (skill_levels[7] >= 2 && frame_time >= 3) {
                if (frame == 4) {
                    SetAction(kIdle);
                    return;
                }
                AdvanceShield(*this, 1, false);
            }
        }
        return;
    case 546:
        CheckLedge();
        if (!WindShield(*this, 2, false)) {
            return;
        }
        if (sequence == 3) {
            if (skill_levels[7] >= 4 && frame_time >= 2) {
                if (frame == 4) {
                    SetAction(kIdle);
                    return;
                }
                AdvanceShield(*this, 2, false);
                return;
            }
            if (skill_levels[7] >= 2 && frame_time >= 3) {
                if (frame == 4) {
                    SetAction(kIdle);
                    return;
                }
                AdvanceShield(*this, 2, false);
            }
        }
        return;
    case 547:
        if (sequence == 4) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                SetSequence(4);
                return;
            }
        }
        if (!WindShield(*this, 1, true)) {
            return;
        }
        if (sequence == 3) {
            if (EnteredFrame(*this, 1)) {
                gravity.y = 0.5f;
            }
            if (skill_levels[7] >= 4 && frame_time >= 2) {
                if (frame == 4) {
                    SetAction(kFalling);
                    return;
                }
                AdvanceShield(*this, 1, true);
                return;
            }
            if (skill_levels[7] >= 2 && frame_time >= 3) {
                if (frame == 4) {
                    SetAction(kFalling);
                    return;
                }
                AdvanceShield(*this, 1, true);
            }
        }
        return;
    case 548:
        if (sequence == 4) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                SetSequence(4);
                return;
            }
        }
        if (!WindShield(*this, 2, true)) {
            return;
        }
        if (sequence == 3) {
            if (EnteredFrame(*this, 1)) {
                gravity.y = 0.5f;
            }
            if (skill_levels[7] >= 4 && frame_time >= 2) {
                if (frame == 4) {
                    SetAction(kFalling);
                    return;
                }
                AdvanceShield(*this, 2, true);
                return;
            }
            if (skill_levels[7] >= 2 && frame_time >= 3) {
                if (frame == 4) {
                    SetAction(kFalling);
                    return;
                }
                AdvanceShield(*this, 2, true);
            }
        }
        return;
    case 550:
        MirrorLeap(*this, true);
        return;
    case 551:
        MirrorLeap(*this, false);
        return;
    case 560:
        MetalStream(*this, false);
        return;
    case 561:
        MetalStream(*this, true);
        return;
    case 565:
        AimedMetal(*this, false, false);
        return;
    case 566:
        AimedMetal(*this, false, true);
        return;
    case 567:
        AimedMetal(*this, true, false);
        return;
    case 568:
        AimedMetal(*this, true, true);
        return;
    case 570:
        MetalRain(*this, 1);
        return;
    case 571:
        MetalRain(*this, 2);
        return;
    case 580:
        StoneRing(*this, 200);
        return;
    case 581:
        StoneRing(*this, 450);
        return;
    case 585:
    case 586:
        StoneColumn(*this);
        return;
    case 590:
        StoneArmor(*this, false);
        return;
    case 591:
        StoneArmor(*this, true);
        return;
    case 599:
        ScatterShots(*this);
        return;

    // Spell cards
    case 600:
        CheckLedge();
        SetSpellBackground(5, 2);
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 3)) {
                CastWithTimeStop(*this, -33, 170);
            }
            if (EnteredFrame(*this, 4)) {
                float shot[] = {0, 0, 0};
                Spawn(890, position.x + 66 * direction, position.y + 67, direction, 1, shot, 3);
            }
            if (EnteredFrame(*this, 5)) {
                float shot[] = {0, 0, 0};
                Spawn(850, position.x - 55 * direction, position.y + 230, direction, 1, shot, 3);
                PlayCharacterSound(50);
            }
            if (EnteredFrame(*this, 10)) {
                PlayCharacterSound(3);
            }
        }
        return;
    case 601:
        StreamSpell(*this, false, true);
        return;
    case 651:
        StreamSpell(*this, true, true);
        return;
    case 602:
        OrbFlight(*this);
        return;
    case 603:
        CheckLedge();
        SetSpellBackground(5, 2);
        if (sequence == 1 && sequence_time > 120) {
            NextSequence();
            return;
        }
        if (sequence == 2 && sequence_time > 60) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            sequence_time = 0;
        }
        if (!sequence && frame == 8 && !frame_time) {
            SetTimeStop(40);
            SpellFlash(*this, 20, 240);
            float shot[] = {0, 0, 0};
            Spawn(853, position.x + 20, position.y + 240, direction, 1, shot, 3);
            SpendSpellCard(*this);
            PlayCharacterSound(53);
        }
        return;
    case 604:
        CheckLedge();
        SetSpellBackground(5, 2);
        if (sequence == 1 && sequence_time >= 90) {
            NextSequence();
            return;
        }
        if (sequence == 2 && sequence_time >= 90) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 2)) {
            CastWithTimeStop(*this, -10, 85);
        }
        if (EnteredSequence(*this, 1)) {
            float shot[] = {0, 0, 0};
            Spawn(854, position.x, position.y, direction, -1, shot, 3);
            shot[1] = 0.3f;
            shot[2] = 8;
            Spawn(854, position.x, position.y, direction, -1, shot, 3);
            PlayCharacterSound(55);
            sequence_time = 0;
        }
        return;
    case 605:
        FiveElements(*this);
        return;
    case 606:
        CheckLedge();
        SetSpellBackground(5, 2);
        if (sequence == 1 && sequence_time >= 32) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 4)) {
            CastWithTimeStop(*this, 30, 95);
        }
        if (EnteredSequence(*this, 1)) {
            float shot[] = {0, 0, 0};
            Spawn(856, position.x, position.y + 210, direction, 1, shot, 3);
            PlayCharacterSound(12);
            spell_606_time = 360;
        }
        return;
    case 607:
        CheckLedge();
        SetSpellBackground(5, 2);
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                CastWithTimeStop(*this, 30, 100);
            }
            if (EnteredFrame(*this, 9)) {
                float shot[] = {0, 0, 0};
                Spawn(857, position.x, position.y + 210, direction, -1, shot, 3);
                shot[0] = 180;
                shot[2] = 1;
                Spawn(857, position.x, position.y + 210, direction, -1, shot, 3);
                PlayCharacterSound(57);
            }
        }
        return;
    case 610:
        CheckLedge();
        SetSpellBackground(5, 2);
        if (sequence == 1 && sequence_time >= 48) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            float shot[] = {0, 0, 0};
            Spawn(860, position.x, 0, direction, -1, shot, 3);
            PlayCharacterSound(58);
        }
        if (!sequence && EnteredFrame(*this, 2)) {
            CastWithTimeStop(*this, 13, 86);
        }
        return;
    case 611:
        StreamSpell(*this, false, false);
        return;
    case 661:
        StreamSpell(*this, true, false);
        return;
    case 612:
        CheckLedge();
        SetSpellBackground(5, 2);
        if (sequence == 1 && sequence_time >= 40) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                CastWithTimeStop(*this, 30, 100);
            }
            if (EnteredFrame(*this, 9)) {
                ShakeCamera(5);
                PlayCharacterSound(17);
                float shot[] = {-90, 100, 0, 0};
                Spawn(862, position.x + 150, position.y - 512, 1, -1, shot, 4);
                Spawn(862, position.x - 150, position.y - 512, -1, -1, shot, 4);
            }
        }
        return;
    case 613:
        CheckLedge();
        SetSpellBackground(5, 2);
        if (sequence == 1 && sequence_time > 40) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                float shot[] = {0, 0, 3};
                Spawn(863, position.x + direction * attack_frame->effect_x,
                      position.y - attack_frame->effect_y, direction, 1, shot, 3);
            }
            if (EnteredFrame(*this, 8)) {
                CastWithTimeStop(*this, 20, 240);
                PlayCharacterSound(53);
            }
        }
        if (EnteredSequence(*this, 1)) {
            float shot[] = {0, 0, 5, 0};
            shot[3] = shot[0] - 90;
            Spawn(863, position.x + direction * attack_frame->effect_x,
                  position.y - attack_frame->effect_y + 50, direction, 1, shot, 4);
        }
        return;
    case 695:
        SystemCard(*this, 7);
        return;
    case 696:
        CheckLedge();
        if (preserve_speed) {
            BrakeSlide(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 3)) {
                float shot[] = {0, 0, 0};
                Spawn(848, position.x, position.y, direction, 1, shot, 3);
            }
            if (EnteredFrame(*this, 5)) {
                PlayCommonSound(27);
                preserve_speed = false;
            }
        }
        return;

    // Story cards and entrances
    case 710:
        StoryOrbits(*this);
        return;
    case 720:
        StorySpiral(*this);
        return;
    case 721:
        Reposition(*this);
        return;
    case 730:
        if (sequence == 1 || sequence == 2) {
            if (sequence == 1 && sequence_time >= 32) {
                NextSequence();
                return;
            }
            speed.y -= gravity.y;
            if (speed.y < 0) {
                speed.y = 0;
            }
            speed.x = (640 - position.x) * -0.1f;
            if (speed.x > 10) {
                speed.x = 10;
            }
            if (speed.x < -10) {
                speed.x = -10;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            direction = -1;
            speed.y = 15;
            gravity.y = 0.5f;
        }
        return;
    case 770:
        if (Advance()) {
            SetAction(kStoryIdle);
        }
        if (!sequence && EnteredFrame(*this, 7)) {
            story::BeginArmoredCard(*this, 2);
        }
        return;
    case 788:
        if (Advance()) {
            SetAction(kStoryIdle);
        }
        return;
    case 795:
        if (story::LandedDuringEntrance(*this)) {
            SetSequence(1);
            position.y = GroundHeight();
            Stop();
            PlayCommonSound(30);
        } else if (Advance()) {
            SetAction(kStoryIdle);
        }
        return;
    case 797:
        StoryEntrance(*this, false);
        return;
    case 798:
        StoryEntrance(*this, true);
        return;
    default:
        UpdateCommonAction();
        return;
    }
    Advance();
}
