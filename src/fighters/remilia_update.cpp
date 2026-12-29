#include "fighters/remilia.h"

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/flight_update.h"
#include "fighters/remilia_shots.h"
#include "fighters/remilia_skills.h"
#include "fighters/remilia_spells.h"
#include "fighters/remilia_story.h"
#include "fighters/remilia_update.h"
#include "fighters/spell_update.h"
#include "fighters/story_motion.h"

void Remilia::Update() {
    using namespace action_update;
    using namespace remilia_update;

    center_x = 0;
    center_y = 76;
    GuardEffect(*this, 35, 95, 55, 55, 85, 90);

    // Spell 608 grants life drain. The current tick gets the bonus even
    // when the timer reaches zero or the start of another spell cancels it.
    if (drain_time > 0) {
        --drain_time;
        life_drain = 0.75f;
        defense_scale *= 1.2f;
        if (hp <= 0) {
            drain_time = 0;
        }
        if (action >= 600 && action <= 689 && !sequence && !frame) {
            drain_time = 0;
        }
    }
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
        SetHorizontalSpeed(6.5f);
        break;
    case kWalkBack:
        CheckLedge();
        SetHorizontalSpeed(-6.5f);
        break;
    case kJump:
        Jump(*this, 0, 19, 0.95f);
        return;
    case kJumpForward:
        Jump(*this, 7, 18, 0.95f);
        return;
    case kJumpBack:
        Jump(*this, -7, 18, 0.95f);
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
        Wakeup(*this, 15.5f);
        return;
    case 198:
        Wakeup(*this, -15.5f);
        return;
    case kLastWakeup:
        if (sequence == 0 || sequence == 3) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                SetSequence(3);
                return;
            }
        }
        if (FinishWakeup(*this)) {
            return;
        }
        if (sequence == 3 && frame == 2 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        if (EnteredSequence(*this, 1)) {
            speed.y = 6;
            speed.x = 0;
            gravity.y = 0.75f;
        }
        return;

    // Both ground dashes leave the ground. Sequence 3 brakes after landing.
    case kDashForward:
        GroundDash(*this, false);
        return;
    case kDashBack:
        GroundDash(*this, true);
        return;
    case kAirDashForward:
        AirDash(*this, false);
        return;
    case kAirDashBack:
        AirDash(*this, true);
        return;
    case kDashStop:
        CheckLedge();
        speed.x -= 0.5f;
        if (speed.x < 0) {
            speed.x = 0;
            preserve_speed = false;
        }
        if (Advance()) {
            SetAction(kIdle);
            preserve_speed = false;
        }
        return;
    // Keep each high jump's landing check in the switch. VC8 retains distinct
    // entries for the jump cancels and guard escapes with identical speeds.
    case kJumpCancel:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 0, 23, 1);
        return;
    case kJumpCancelForward:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 14, 17.5f, 0.9f);
        return;
    case kJumpCancelBack:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, -14, 17.5f, 0.9f);
        return;
    case 211:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 3, 23, 1);
        return;
    case 212:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 14, 17.5f, 0.9f);
        return;
    case kFlight:
        if (sequence == 1 || sequence == 2) {
            if (position.y > 680 && speed.y > 0) {
                speed.y = 0;
            }
            if (frame >= 8) {
                speed.y -= gravity.y;
            }
        }
        if (sequence == 3 || sequence == 4) {
            speed.y -= gravity.y;
        }
        if (IsLanding()) {
            position.y = GroundHeight();
            speed.y = 0;
            if (sequence == 1 || sequence == 2) {
                Reset();
                SetAction(215);
            } else {
                SetAction(kLand);
                Stop();
            }
            return;
        }
        if (Advance()) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 4)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            if (weather == kFreeGuardEscape) {
                SpendSpirit(100, 45);
            } else {
                SpendSpirit(200, 45);
            }
            PlayCommonSound(31);
            action_data[2] = action_data[1] - static_cast<short>(action_values[1]);
            speed.x = Cos(action_values[1]) * action_values[0];
            speed.y = Sin(action_values[1]) * action_values[0];
            rotation.z = -action_values[1];
            if (speed.x < 0) {
                rotation.z = 180 - action_values[1];
            }
            if (speed.x < 0 && sequence == 1) {
                SetSequence(2);
            }
            return;
        }
        if ((sequence == 1 || sequence == 2) && EnteredFrame(*this, 7)) {
            Reset();
            speed.x = Cos(action_values[1]) * 4;
            speed.y = Sin(action_values[1]) * 4;
            TurnKeepingSpeed();
        }
        if (EnteredSequence(*this, 2)) {
            Reset();
            SetSequence(3);
            return;
        }
        if (EnteredSequence(*this, 3)) {
            Reset();
        }
        return;
    case 215:
        CheckLedge();
        if (speed.x > 0) {
            speed.x -= 1.25f;
            if (speed.x < 0) {
                speed.x = 0;
            }
        }
        if (speed.x < 0) {
            speed.x += 1.25f;
            if (speed.x > 0) {
                speed.x = 0;
            }
        }
        if (Advance()) {
            SetAction(kIdle);
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
        }
        return;
    case 217: // Flight aimed at the opponent
        if (Advance()) {
            SetAction(kFalling);
            return;
        }
        if (action_update::EnteredSequence(*this, 1)) {
            PlayCommonSound(31);
        }
        if (action_update::EnteredSequence(*this, 6)) {
            SetAction(kFalling);
            return;
        }
        action_data[1] = static_cast<short>(Atan2(
            opponent->position.y + 100 - position.y,
            (opponent->position.x - position.x) * direction));
        if (sequence == 5 || sequence == 6) {
            speed.y -= gravity.y;
        }
        if (sequence > 0 && sequence < 5) {
            flight_update::Steer(*this, 0, 1);
            action_values[0] += 0.3f;
            if (action_values[0] > 17.5f) {
                action_values[0] = 17.5f;
            }
            if (weather == kFreeGuardEscape) {
                SpendSpirit(15, 1);
            } else {
                SpendSpirit(20, 60);
            }
            flight_update::OrientSprite(*this);
            if (flight_update::CanRecover(*this, 20)) {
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
        HighJump(*this, 0, 22.5f, 0.85f);
        return;
    case 221:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 14, 17.5f, 0.9f);
        return;
    case kEscapeDownBack:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, -14, 17.5f, 0.9f);
        return;
    case kEscapeForward:
        CheckLedge();
        preserve_speed = true;
        if (Advance()) {
            SetAction(kIdle);
        }
        if (EnteredSequence(*this, 1) && !action_data[0]) {
            SetHorizontalSpeed(8);
            DashBurst(*this, 80, 80);
        }
        if (sequence == 1) {
            DashDust(*this, false);
            ++action_data[0];
            if ((direction * input.horizontal <= 0 && action_data[0] > 15) ||
                action_data[0] > 45) {
                NextSequence();
                return;
            }
        }
        if (sequence == 2) {
            speed.x -= 0.5;
            if (speed.x < 0) {
                speed.x = 0;
            }
        }
        return;
    case kEscapeBack:
        if (sequence == 0 || sequence == 3) {
            CheckLedge();
        }
        if (sequence == 3) {
            speed.x += 2;
            if (speed.x > 0) {
                speed.x = 0;
            }
        }
        if (!IsGrounded()) {
            DashDust(*this, true);
        }
        if (sequence < 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                gravity.y = speed.y = 0;
                position.y = GroundHeight();
                SetSequence(3);
                return;
            }
        }
        if (Advance()) {
            SetAction(kIdle);
            gravity.y = speed.x = 0;
            return;
        }
        if (EnteredSequence(*this, 1) && !action_data[0]) {
            action_data[0] = 1;
            SetHorizontalSpeed(-15);
            speed.y = 4.5f;
            gravity.y = 0.5f;
            BackDashBurst(*this, 80);
        }
        return;
    case kEscapeAirBack:
        if (sequence == 2) {
            speed.y -= gravity.y;
        }
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(kLand);
            return;
        }
        ContinueAirDash(*this, true, true);
        return;
    case kEscapeAirForward:
        if (sequence == 2) {
            speed.y -= gravity.y;
        }
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(kLand);
            return;
        }
        ContinueAirDash(*this, false, true);
        return;

    // Strikes
    case 300:
    case 330:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (preserve_speed) {
            BrakeSlide(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(27);
            preserve_speed = false;
        }
        return;
    case 301:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (preserve_speed) {
            BrakeSlide(*this, 0.5f);
        }
        if (frame > 4) {
            BrakeForward(*this, 4);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            speed.x = 20;
        }
        if (EnteredFrame(*this, 4)) {
            speed.x = 5;
            PlayCommonSound(27);
            preserve_speed = false;
        }
        return;
    case 302:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (preserve_speed) {
            BrakeSlide(*this, 0.5f);
        }
        if (!input.buttons[0]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 5)) {
                if (charging == 1) {
                    NextSequence();
                    CreateEffect(62, position.x - direction * 28, position.y + 160, direction, 1);
                    return;
                }
                speed.x = 15;
                SlashTrail(*this, 0);
            }
            FinishSlash(*this, 6);
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                speed.x = 15;
                SlashTrail(*this, 0);
            }
            FinishSlash(*this, 3);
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
        if (EnteredFrame(*this, 2)) {
            PlayCommonSound(28);
            SlashTrail(*this, 3);
        }
        return;
    case 304:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (speed.x > 0) {
            speed.x -= 0.9f;
        }
        if (speed.x < 0) {
            speed.x = 0;
        }
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (EnteredFrame(*this, 4)) {
            speed.x = 25;
            PlayCommonSound(29);
        }
        return;
    case 306:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(28);
        }
        return;
    case 307:
        if (!input.buttons[0]) {
            charging = 0;
        }
        if (sequence >= 2 || (sequence == 0 && frame >= 6)) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Land(*this);
                return;
            }
        }
        if (sequence == 0) {
            if (collision == AttackObject::kArmoredHit ||
                collision == AttackObject::kBlocked) {
                SetSequence(2);
                speed.x = -10;
                speed.y = 10;
                gravity.y = 0.5f;
                return;
            }
            if (frame <= 5 && IsLanding()) {
                NextSequence();
                position.y = GroundHeight();
                speed.y = gravity.y = 0;
                return;
            }
        }
        if (sequence == 1) {
            CheckLedge();
            BrakeForward(*this, 2.5f);
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kIdle);
            Stop();
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 3)) {
                speed.x = 30;
                speed.y = -10;
                gravity.y = 0.6f;
                PlayCommonSound(29);
            }
            if (EnteredFrame(*this, 5)) {
                speed.x = 4;
                speed.y = -2.5f;
            }
        }
        if (sequence == 1 && frame == 1 &&
            collision != AttackObject::kNoContact && frame_time >= 7) {
            NextFrame();
        }
        return;
    case 308:
        if (sequence == 0) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                NextSequence();
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kFalling);
        }
        if (!sequence) {
            if (EnteredFrame(*this, 2)) {
                SlashTrail(*this, 4);
            }
            if (EnteredFrame(*this, 3)) {
                PlayCommonSound(29);
            }
        }
        return;
    case 309:
        if (sequence == 0) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                NextSequence();
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kFalling);
        }
        if (!sequence && EnteredFrame(*this, 3)) {
            PlayCommonSound(29);
            speed.x = 5;
            speed.y = 20;
            gravity.y = 1.5f;
        }
        return;
    case 310:
        RenewContact(*this);
        if (sequence == 1) {
            if (!sequence_time) {
                speed.x = 15;
            }
            if (sequence_time % 8 == 0) {
                PlayCommonSound(27);
            }
            RenewContact(*this);
            if (sequence_time > 30) {
                NextSequence();
                speed.y = 6;
                speed.x *= 0.5f;
            }
        }
        if (sequence == 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                speed.y = 0;
                position.y = GroundHeight();
                SetAction(kFalling);
                return;
            }
        }
        AdvanceOrFall(*this);
        return;
    case 320:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (frame > 1) {
            BrakeForward(*this, 2);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 2)) {
            PlayCommonSound(28);
            preserve_speed = false;
        }
        return;
    case 321:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (frame > 3) {
            BrakeForward(*this, 1.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 2)) {
            SlashTrail(*this, 1);
        }
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(28);
            preserve_speed = false;
        }
        if (EnteredFrame(*this, 7)) {
            PlayCommonSound(28);
            collision = kNoContact;
            speed.x = 10;
            SlashTrail(*this, 2);
        }
        return;
    case 322:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (preserve_speed) {
            BrakeSlide(*this, 0.5f);
        }
        if (!input.buttons[0]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 5)) {
                speed.x = 15;
                SlashTrail(*this, 0);
            }
            FinishSlash(*this, 6);
        }
        return;
    case 325:
        speed.y -= gravity.y;
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            speed.y = gravity.y = 0;
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredFrame(*this, 1)) {
            PlayCommonSound(29);
        }
        return;

    // Light and heavy shots
    case 400:
        CheckLedge();
        CheckCharge(*this, 1);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 2) && charging == 1) {
                ChargeLightShot(*this);
                return;
            }
            if (EnteredFrame(*this, 5)) {
                AimLightShot(*this, -5, 5, false);
                for (float i = 0; i < 6; ++i) {
                    LightShot(*this, 70, 108, 15.0f + i, 10);
                }
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 4)) {
            AimLightShot(*this, -5.0f, 5.0f, false);
            for (int i = 0; i < 10; ++i) {
                LightShot(*this, 70, 108, 25.0f + i, 10);
            }
        }
        return;
    // VC8 aligns this loop differently when it shares a helper with action 400.
    case 401:
        CheckLedge();
        CheckCharge(*this, 1);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 2) && charging == 1) {
                ChargeLightShot(*this);
                return;
            }
            if (EnteredFrame(*this, 5)) {
                AimLightShot(*this, -65, -25, false);
                for (int i = 0; i < 6; ++i) {
                    LightShot(*this, 60, 162, 15.0f + i, 10);
                }
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 4)) {
            AimLightShot(*this, -65.0f, -25.0f, false);
            for (int i = 0; i < 10; ++i) {
                LightShot(*this, 60, 162, 25.0f + i, 10);
            }
        }
        return;
    case 402:
        CheckLedge();
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (EnteredFrame(*this, 4)) {
            AimLightShot(*this, -55, -45, false);
            for (int i = 0; i < 8; ++i) {
                LightShot(*this, 30, 135, 10.0f + i, 15);
            }
        }
        return;
    case 404:
        if (sequence == 2) {
            CheckLedge();
        }
        CheckCharge(*this, 1);
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            SetSequence(2);
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        if (AdvanceAirShot(*this)) {
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 3) && charging == 1) {
                ChargeLightShot(*this);
                return;
            }
            if (EnteredFrame(*this, 4)) {
                AirLightVolley(*this, false, false);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 2)) {
            AirLightVolley(*this, false, true);
        }
        return;
    case 406:
        if (sequence == 2) {
            CheckLedge();
        }
        CheckCharge(*this, 1);
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            SetSequence(2);
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        if (AdvanceAirShot(*this)) {
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 3) && charging == 1) {
                ChargeLightShot(*this);
                return;
            }
            if (EnteredFrame(*this, 4)) {
                AirLightVolley(*this, true, false);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 2)) {
            AirLightVolley(*this, true, true);
        }
        return;
    case 408:
        CheckLedge();
        BrakeForward(*this, 0.5f);
        AdvanceOrIdle(*this);
        if (sequence == 0 && EnteredFrame(*this, 5)) {
            // HandleInput disables dash shots here. The retail code reserves one
            // float but asks Spawn to copy three. See docs/matching.md.
#ifdef TH123_MATCH_RETAIL_LAYOUT
            float shot[1] = {0};
#else
            float shot[3] = {0, 0, 0};
#endif
            Spawn(825, position.x + direction * 106, position.y + 103,
                  direction, 1, shot, 3);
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
    case 410:
        CheckLedge();
        CheckCharge(*this, 2);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 0) {
            if (!frame_time && frame == 3 && charging == 1) {
                CreateEffect(62, position.x + direction * 5,
                             position.y + 107, direction, 1);
                NextSequence();
                return;
            }
            if (!frame_time && frame == 5) {
                BeginHeavyShot(*this);
                HeavyShot(*this, 0, 0);
            }
        }
        if (sequence == 1) {
            if (!frame_time && frame == 3) {
                BeginHeavyShot(*this);
                HeavyShot(*this, 0, 2);
            }
            if (!frame_time && frame == 5) {
                HeavyShot(*this, 20, 2);
            }
            if (EnteredFrame(*this, 7)) {
                HeavyShot(*this, -20, 2);
            }
        }
        return;
    case 411:
        CheckLedge();
        CheckCharge(*this, 2);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
        }
        if (sequence == 0 && EnteredFrame(*this, 7) && charging) {
            CreateEffect(62, position.x - direction * 140, position.y + 160, direction, 1);
            NextSequence();
        }
        return;
    case 412:
        CheckLedge();
        AdvanceOrIdle(*this);
        if (sequence == 0 && EnteredFrame(*this, 4)) {
            BeginHeavyShot(*this);
            float shot[3] = {-70, 12, 0};
            Spawn(801, position.x + direction * 83, position.y + 180, direction, 1, shot, 3);
            PlayCharacterSound(1);
        }
        return;
    case 414:
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        if (sequence < 2) {
            CheckCharge(*this, 2);
        }
        if (!AdvanceAirShot(*this)) {
            AirHeavyShot(*this, 2);
        }
        return;
    case 415:
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        if (sequence < 2) {
            CheckCharge(*this, 2);
        }
        if (!AdvanceAirShot(*this)) {
            AirHeavyShot(*this, 0);
        }
        return;
    case 416:
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        CheckCharge(*this, 2);
        if (AdvanceAirShot(*this)) {
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 2) && charging) {
                NextSequence();
                CreateEffect(62, position.x - direction * 50, position.y + 100, direction, 1);
                return;
            }
            if (EnteredFrame(*this, 5)) {
                DownwardVolley(*this, false);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 3)) {
            DownwardVolley(*this, true);
        }
        return;
    case 418:
        CheckLedge();
        BrakeForward(*this, 0.5f);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            float shot[3] = {0, 0, 0};
            Spawn(819, position.x, position.y, direction, 1, shot, 3);
        }
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(29);
            preserve_speed = false;
        }
        return;

    // Skills
    case 500:
        if ((sequence == 0 && frame <= 3) ||
            sequence == 2) {
            CheckLedge();
        }
        skill_index = 0;
        if (collision) {
            action_data[0] = 1;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            position.y = GroundHeight();
            speed.x = 20;
            gravity.y = speed.y = 0;
            SetSequence(2);
        }
        if (sequence == 1 &&
            (collision == AttackObject::kBlocked ||
             collision == AttackObject::kArmoredHit)) {
            speed.x = 20;
            NextSequence();
            gravity.y = speed.y = 0;
            position.y = GroundHeight();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            RushBurst(*this);
            speed.x = 30;
            speed.y = 12;
            gravity.y = 2;
            SpendSpirit(200, 120);
            GainCardGauge(50);
            PlayCharacterSound(10);
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        if (sequence == 2) {
            BrakeForward(*this, 2);
            RushRecovery(*this);
        }
        return;
    case 501:
        if ((sequence == 0 && frame <= 3) ||
            sequence == 2 || sequence == 5) {
            CheckLedge();
        }
        if (collision) {
            action_data[0] = 1;
        }
        skill_index = 0;
        speed.y -= gravity.y;
        if (IsLanding()) {
            position.y = GroundHeight();
            gravity.y = speed.y = 0;
            if (sequence <= 1) {
                SetSequence(2);
            } else if (sequence <= 4) {
                speed.x = 20;
                SetSequence(5);
            }
        }
        if ((sequence == 1 || sequence == 4) &&
            (collision == AttackObject::kBlocked ||
             collision == AttackObject::kArmoredHit)) {
            speed.x = 20;
            NextSequence();
            gravity.y = speed.y = 0;
            position.y = GroundHeight();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            RushBurst(*this);
            speed.x = 17.5f;
            speed.y = 12;
            gravity.y = 2;
            SpendSpirit(200, 120);
            GainCardGauge(50);
            PlayCharacterSound(10);
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 4)) {
            collision = AttackObject::kNoContact;
            collision_limit = 1;
            RushBurst(*this);
            speed.x = 27.5f;
            speed.y = 15;
            gravity.y = 2;
            PlayCharacterSound(10);
        }
        if (EnteredSequence(*this, 5)) {
            SetAction(kFalling);
            return;
        }
        if (sequence == 2 || sequence == 5) {
            BrakeForward(*this, 2);
            if (sequence == 5) {
                RushRecovery(*this);
            }
        }
        return;
    // Each follow-up consumes the current input history and restarts action 505
    // at its chosen sequence. No further sequence checks run on that tick.
    case 505:
        CheckLedge();
        skill_index = 4;
        if (sequence == 0 || sequence == 1 ||
            sequence == 2 || sequence == 4) {
            if (speed.x > 0) {
                BrakeForward(*this, 0.4f);
            }
        }
        if (sequence == 3 && speed.x > 0 && frame >= 9) {
            BrakeForward(*this, 0.7f);
        }
        CheckCharge(*this, 1);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kIdle);
            return;
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kIdle);
            return;
        }
        if (EnteredSequence(*this, 4)) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 0) {
            if (frame >= 7 && (skill_commands & 6)) {
                RushFollowup(*this, 1);
                return;
            }
            FirstRush(*this, false);
        }
        if (sequence == 1) {
            if (frame >= 7) {
                if (skill_commands & 2) {
                    RushFollowup(*this, 2);
                    return;
                }
                if (skill_commands & 4) {
                    RushFollowup(*this, 3);
                    return;
                }
            }
            if (!frame_time && frame == 5) {
                speed.x = 30;
                SkillFlash(*this, -1);
                RushTrail(*this, 1);
            }
            if (!frame_time && frame == 6) {
                PlayCharacterSound(21);
                speed.x = 5;
                GainCardGauge(30);
            }
        }
        if (sequence == 2) {
            if (!frame_time && frame == 6) {
                if (charging) {
                    SetSequence(4);
                    CreateEffect(62,
                        position.x + direction * attack_frame->effect_x,
                        position.y - attack_frame->effect_y, direction, 1);
                    return;
                }
                speed.x = 20;
                SkillFlash(*this, -1);
                RushTrail(*this, 2);
            }
            if (EnteredFrame(*this, 8)) {
                PlayCharacterSound(22);
                speed.x = 5;
                GainCardGauge(30);
            }
        }
        if (sequence == 3) {
            if (EnteredFrame(*this, 7)) {
                speed.x = 20;
            }
            if (EnteredFrame(*this, 9)) {
                PlayCharacterSound(22);
                GainCardGauge(30);
            }
        }
        if (sequence == 4) {
            FinalRush(*this, 1);
        }
        return;
    case 506:
        CheckLedge();
        skill_index = 4;
        if (!sequence && speed.x > 0) {
            BrakeForward(*this, 0.4f);
        }
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (frame >= 7 && (skill_commands & 6)) {
                RushFollowup(*this, 1);
                return;
            }
            FirstRush(*this, true);
        }
        return;
    case 510:
        CrossForward(*this);
        return;
    case 511:
        if (BeginCrossingRush(*this, true)) {
            return;
        }
        if (EnteredSequence(*this, 1)) {
            ReverseRush(*this, true);
        }
        if (sequence == 1) {
            if (frame >= 3) {
                BrakeForward(*this, 1);
            }
            if (collision) {
                NextSequence();
                collision = AttackObject::kNoContact;
                collision_limit = 1;
                speed.x = 15;
                return;
            }
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kIdle);
            return;
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kIdle);
            return;
        }
        if (EnteredSequence(*this, 4)) {
            ReverseRush(*this, true);
            SetSequence(1);
            return;
        }
        if (sequence == 2) {
            if (frame >= 2) {
                BrakeForward(*this, 1);
            }
            if (EnteredFrame(*this, 3)) {
                PlayCharacterSound(21);
                RushBurst(*this);
            }
        }
        return;
    case 520:
        Ring(*this, false);
        return;
    case 521:
        Ring(*this, true);
        return;
    case 525:
        CheckLedge();
        HoldFamiliar(*this, false);
        return;
    case 526:
        if (sequence <= 3) {
            CheckLedge();
        }
        if (FamiliarReturned(*this)) {
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            FamiliarPair(*this, true);
        }
        if (EnteredSequence(*this, 4)) {
            SetAction(kIdle);
        }
        return;
    case 527:
        if (sequence == 4) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(4);
                return;
            }
        }
        HoldFamiliar(*this, true);
        return;
    case 528:
        if (sequence == 7) {
            CheckLedge();
        } else if (sequence <= 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(7);
                return;
            }
        }
        if (FamiliarReturned(*this)) {
            return;
        }
        AdvanceOrIdle(*this);
        if (sequence == 3 && EnteredFrame(*this, 5)) {
            gravity.y = 0.5f;
        }
        if (EnteredSequence(*this, 4)) {
            SetAction(kFalling);
        }
        if (EnteredSequence(*this, 7)) {
            SetAction(kFalling);
        }
        if (EnteredSequence(*this, 1)) {
            FamiliarPair(*this, true);
        }
        return;
    case 530:
        LightArcShot(*this);
        return;
    case 531:
        if (AdvanceArcShot(*this, true)) {
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 10) && charging) {
                CreateEffect(62, position.x - direction * 140,
                             position.y + 160, direction, 1);
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 12)) {
                ArcVolley(*this, true, false);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 3)) {
            ArcVolley(*this, true, true);
        }
        return;
    case 540:
        if (LandSpiral(*this)) {
            return;
        }
        Spiral(*this, false);
        return;
    case 541:
        if (sequence == 0 || sequence == 6) {
            CheckLedge();
        }
        skill_index = 2;
        if (sequence == 0 && skill_levels[2] >= 1) {
            strike_immunity = 2;
        }
        if (sequence < 6) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                SetSequence(6);
                position.y = GroundHeight();
                return;
            }
        }
        Spiral(*this, true);
        return;
    case 545:
        UpwardShot(*this, -70);
        return;
    case 546:
        UpwardShot(*this, -50);
        return;
    case 550:
        LightBite(*this);
        return;
    case 551:
        if (LandBite(*this)) {
            return;
        }
        skill_index = 10;
        if (Advance()) {
            SetAction(kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 5)) {
                GainCardGauge(50);
                SpendSpirit(200, 120);
                speed.x = 22.5f;
                PlayCharacterSound(26);
            }
            if (frame >= 13) {
                BrakeForward(*this, 0.5f);
            }
            collision_limit = opponent->IsGrounded() ? 1 : 0;
            if (collision == AttackObject::kHitContact ||
                collision == AttackObject::kArmoredHit) {
                Stop();
                NextSequence();
                opponent->SetAction(100);
                opponent->hit_stop = 600;
                position.x = opponent->position.x - direction * 50;
                position.y = opponent->position.y;
                return;
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 4)) {
            DrainFlash(*this, 6, 6);
        }
        if (EnteredSequence(*this, 2)) {
            PlayCharacterSound(25);
        }
        if (sequence == 2) {
            DrainDamage(*this);
            if (sequence_time >= 90) {
                NextSequence();
                return;
            }
        }
        if (sequence == 3 && EnteredFrame(*this, 2)) {
            ReleaseBite(*this, true);
        }
        return;
    case 560:
        BackwardWallDive(*this);
        return;
    case 561:
        if (AimWallDive(*this, true)) {
            return;
        }
        if (sequence == 1 || sequence == 2) {
            speed.y -= gravity.y;
        }
        if (sequence == 2) {
            if (WallDirection()) {
                gravity.y = speed.y = speed.x = 0;
                direction = -direction;
                NextSequence();
                return;
            }
            if (IsLanding()) {
                Stop();
                SetSequence(5);
                position.y = GroundHeight();
                return;
            }
        }
        if (sequence == 3 && frame == 2 &&
            frame_time >= (16) && skill_levels[3] >= 1) {
            NextFrame();
        }
        if (sequence == 4) {
            if (IsLanding()) {
                Reset();
                position.y = GroundHeight();
                speed.y = 0;
                NextSequence();
            }
            if (WallDirection() || collision == AttackObject::kBlocked ||
                collision == AttackObject::kArmoredHit) {
                Reset();
                SetAction(564);
                speed.x = -12.5f;
                speed.y = 10;
                gravity.y = 0.5f;
                return;
            }
            if (sequence_time >= 45) {
                Reset();
                SetAction(564);
                SetSequence(2);
                return;
            }
        }
        if (sequence == 5) {
            BrakeForward(*this, 5);
        }
        return;
    case 564:
        if (sequence == 3) {
            CheckLedge();
        }
        if (!IsGrounded()) {
            speed.y -= gravity.y;
            speed.x += 0.5f;
            if (speed.x > -2) {
                speed.x = -2;
            }
        }
        if (position.y + speed.y <= GroundHeight() && speed.y < 0) {
            SetSequence(3);
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceOrIdle(*this);
        return;
    case 565:
        VerticalDive(*this, 20);
        return;
    case 566:
        VerticalDive(*this, 40);
        return;
    case 570:
        AirShot(*this, false);
        return;
    case 571:
        AirShot(*this, true);
        return;

    // Spell cards
    case 600:
        if (EnteredSequence(*this, 0)) {
            CastSpell(*this, 0, 200);
        }
        if (sequence == 6) {
            CheckLedge();
        }
        SetSpellBackground(6, 2);
        if (sequence == 3 && sequence_time > 60) {
            NextSequence();
            gravity.y = 0.4f;
            return;
        }
        if (FloatAboveStage(*this, 240)) {
            return;
        }
        if (EnteredSequence(*this, 2)) {
            float effect[] = {0, 0, 0};
            Spawn(850, position.x, GroundHeight(),
                  direction, 1, effect, 3);
            PlayCharacterSound(50);
        }
        return;
    case 601:
        ThrowSpell(*this, 851, 60, false);
        return;
    case 602:
        if (!sequence || sequence == 6) {
            CheckLedge();
        }
        if (sequence <= 3) {
            SetSpellBackground(6, 2);
            if (sequence == 3 && ++action_data[0] >= (20)) {
                gravity.y = 0.5f;
                NextSequence();
                speed.y *= 0.5f;
                speed.x *= 0.5f;
                return;
            }
        }
        if (sequence == 2 || sequence == 3) {
            RushSpark(*this, 852, 75, 145);
        }
        if (sequence == 4 || sequence == 5) {
            speed.x -= 0.2f;
            if (speed.x < 2) {
                speed.x = 2;
            }
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(6);
                return;
            }
        }
        if (collision && collision_limit > 0 && ++action_data[1] >= 3) {
            action_data[1] = 0;
            collision = AttackObject::kNoContact;
        }
        AdvanceOrIdle(*this);
        if (sequence == 0 && EnteredFrame(*this, 3)) {
            CastSpell(*this, -53, 76);
        }
        if (EnteredSequence(*this, 1)) {
            speed.y = speed.x = 15;
            PlayCharacterSound(54);
        }
        if (EnteredSequence(*this, 5)) {
            SetAction(kFalling);
        }
        return;
    case 603:
        if (sequence == 6) {
            CheckLedge();
        }
        SetSpellBackground(6, 2);
        if (sequence == 2) {
            if (sequence_time % 7 == 0) {
                float effect[] = {0, 0, 6};
                Spawn(853, position.x + 400 - RandomRange(800),
                      GroundHeight() + 50 - RandomRange(100),
                              direction, 1, effect, 3);
            }
            if (sequence_time >= 120) {
                NextSequence();
                return;
            }
        }
        if (sequence == 3 && sequence_time >= 24) {
            NextSequence();
            gravity.y = 0.4f;
            return;
        }
        if (sequence == 1 || sequence == 2 || sequence == 3) {
            position.y = GroundHeight() + 320 - action_values[0];
            if (action_values[0] != 0) {
                action_values[0] *= 0.95f;
            }
            if (action_values[0] <= 1) {
                action_values[0] = 0;
            }
        }
        if (sequence >= 4 && sequence <= 5) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                SetSequence(6);
                position.y = GroundHeight();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            speed.y = 0;
        }
        if (!sequence && EnteredFrame(*this, 3)) {
            CastSpell(*this, 0, 200);
        }
        if (EnteredSequence(*this, 1)) {
            float effect[] = {0, 0, 0};
            Spawn(853, position.x, GroundHeight(),
                  direction, 1, effect, 3);
            effect[2] = 4;
            Spawn(853, position.x, GroundHeight(),
                  direction, 1, effect, 3);
            effect[2] = 5;
            Spawn(853, position.x, position.y + 200,
                  direction, 1, effect, 3);
            PlayCharacterSound(51);
        }
        return;
    case 604:
        ThrowSpell(*this, 854, 100, true);
        return;
    case 605:
        if (!sequence || sequence == 4) {
            CheckLedge();
        }
        if (sequence <= 1) {
            SetSpellBackground(6, 2);
            if (sequence == 1 && ++action_data[0] >= (45)) {
                gravity.y = 0.5f;
                NextSequence();
                speed.y *= 0.5f;
                speed.x *= 0.5f;
                return;
            }
        }
        if (sequence == 1) {
            RushSpark(*this, 855, 90, 125);
        }
        if (sequence == 2 || sequence == 3) {
            speed.x -= 0.2f;
            if (speed.x < 2) {
                speed.x = 2;
            }
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(4);
                return;
            }
        }
        if (collision && collision_limit > 0 && ++action_data[1] >= 3) {
            action_data[1] = 0;
            collision = AttackObject::kNoContact;
        }
        AdvanceOrIdle(*this);
        if (sequence == 0 && EnteredFrame(*this, 1)) {
            CastSpell(*this, -53, 76);
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = 27.5f;
            speed.y = 15;
            PlayCharacterSound(55);
            float trail[] = {0, 0, 2};
            Spawn(855, position.x + direction * 90, position.y + 125, direction, 1, trail, 3);
        }
        return;
    case 606:
        if (sequence > 3 || (sequence == 3 && frame >= 3)) {
            SetSpellBackground(6, 2);
        }
        if (sequence == 5) {
            CheckLedge();
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            action_data[0] = 1;
            speed.x = -25;
            speed.y = 25;
            gravity.y = 0.3f;
            PlayCharacterSound(13);
        }
        if (EnteredSequence(*this, 4)) {
            speed.x = 50;
            speed.y -= 25;
            PlayCharacterSound(56);
            float trail[3] = {0, 0, 2};
            Spawn(856, position.x + direction * 90, position.y + 25,
                  direction, 1, trail, 3);
            return;
        }
        if (sequence == 1 || sequence == 2) {
            speed.y -= gravity.y;
        }
        if (sequence == 2) {
            if (WallDirection()) {
                gravity.y = speed.y = speed.x = 0;
                NextSequence();
                return;
            }
            if (IsLanding()) {
                Stop();
                SetSequence(5);
                position.y = GroundHeight();
                return;
            }
        }
        if (sequence == 3 && EnteredFrame(*this, 3)) {
            CastSpell(*this, -53, 76);
        }
        if (sequence == 4) {
            RushSpark(*this, 856, 90, 125);
            if (IsLanding()) {
                Reset();
                position.y = GroundHeight();
                speed.y = 0;
                NextSequence();
            }
        }
        if (sequence == 5) {
            BrakeForward(*this, 5);
        }
        return;
    case 607:
        OrbitSpell(*this);
        return;
    case 608:
        CheckLedge();
        SetSpellBackground(6, 2);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            CastSpell(*this, -5, 112);
        }
        if (EnteredFrame(*this, 4)) {
            float aura[] = {0, 0, 0};
            Spawn(858, position.x, position.y, direction, 1, aura, 3);
            PlayCharacterSound(63);
        }
        if (frame >= 4) {
            drain_time = 600;
        }
        return;
    case 609:
        DashSpell(*this);
        return;
    case 695:
        SystemCard(*this, 7);
        return;
    case 696:
        CheckLedge();
        BrakeForward(*this, 0.5f);
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                speed.x = 15;
            }
            if (EnteredFrame(*this, 7)) {
                PlayCommonSound(29);
            }
            if (EnteredFrame(*this, 8)) {
                speed.x = 0;
            }
        }
        return;

    // The story dashes skip CheckLedge, unlike Marisa and Sanae.
    case 707:
        story::Dash(*this, false);
        return;
    case 708:
        story::Backstep(*this, true, false);
        return;
    case 709:
        StoryLanding(*this);
        return;
    case 710:
        if (sequence == 1) {
            if (sequence_time >= 120) {
                NextSequence();
                return;
            }
            if (sequence_time % 15 == 0) {
                float orbit[4];
                switch (g_Difficulty) {
                case 3:
                    if (action_values[0] < 4) {
                        const double offset = action_values[0] * 90.0;
                        orbit[0] = static_cast<float>(offset + action_values[2]);
                        orbit[1] = 0;
                        orbit[2] = 1;
                        orbit[3] = 0;
                        StoryFamiliar(*this, orbit);
                        if (action_values[0] == 0) {
                            orbit[2] = 0;
                            StoryFamiliar(*this, orbit);
                        }
                        owner->PlayCharacterSound(16);
                        ++action_values[0];
                    }
                    break;
                case 2:
                    if (action_values[0] < 3) {
                        const double offset = action_values[0] * 120.0;
                        orbit[0] = static_cast<float>(offset + action_values[2]);
                        orbit[1] = 0;
                        orbit[2] = 1;
                        orbit[3] = 0;
                        StoryFamiliar(*this, orbit);
                        orbit[0] = 0;
                        if (action_values[0] == 0) {
                            orbit[2] = 0;
                            StoryFamiliar(*this, orbit);
                        }
                        owner->PlayCharacterSound(16);
                        ++action_values[0];
                    }
                    break;
                case 1:
                    LimitAim(*this);
                    if (action_values[0] < 2) {
                        double angle = action_values[0] * 90.0;
                        angle += action_values[2] - 45.0;
                        orbit[0] = static_cast<float>(angle);
                        orbit[1] = 0;
                        orbit[2] = 1;
                        orbit[3] = 0;
                        StoryFamiliar(*this, orbit);
                        const double offset = action_values[0] * 90.0;
                        orbit[0] = static_cast<float>(offset + action_values[2]);
                        if (action_values[0] == 0) {
                            orbit[2] = 0;
                            StoryFamiliar(*this, orbit);
                        }
                        owner->PlayCharacterSound(16);
                        ++action_values[0];
                    }
                    break;
                case 0:
                    LimitAim(*this);
                    if (action_values[0] == 0) {
                        orbit[0] = action_values[2];
                        orbit[1] = 0;
                        orbit[2] = 1;
                        orbit[3] = 0;
                        StoryFamiliar(*this, orbit);
                        orbit[2] = 0;
                        StoryFamiliar(*this, orbit);
                        owner->PlayCharacterSound(16);
                        ++action_values[0];
                    }
                    break;
                }
            }
        }
        if (sequence == 2 && sequence_time >= 60) {
            NextSequence();
            return;
        }
        AdvanceStory(*this);
        if (EnteredSequence(*this, 1)) {
            action_values[2] = -Atan2(opponent->position.y - position.y,
                (opponent->position.x - position.x) * direction);
        }
        return;
    case 711:
        if (sequence == 5) {
            CheckLedge();
        }
        if (sequence == 2 && sequence_time > 60) {
            NextSequence();
            gravity.y = 0.4f;
            return;
        }
        if (sequence >= 3 && sequence <= 4) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                SetSequence(5);
                position.y = GroundHeight();
                return;
            }
        }
        AdvanceStory(*this);
        if (EnteredSequence(*this, 1)) {
            speed.y = 0;
        }
        if (EnteredSequence(*this, 2)) {
            float effect[] = {0, 0, 0};
            Spawn(850, position.x, GroundHeight(),
                  direction, 1, effect, 3);
            PlayCharacterSound(50);
        }
        return;
    case 720:
        if (sequence == 0 || sequence == 6) {
            CheckLedge();
        }
        if (sequence == 1 && position.y >= 1280) {
            position.y = 1280;
            Stop();
            NextSequence();
            return;
        }
        if (sequence == 2) {
            switch (g_Difficulty) {
            case 3:
                MarkDive(*this, 45, 120);
                break;
            case 2:
                MarkDive(*this, 30, 100);
                break;
            case 1:
                MarkDive(*this, 15, 80);
                break;
            case 0:
                MarkDive(*this, 0, 60);
                break;
            }
            if (sequence_time >= 60) {
                NextSequence();
                float trail[] = {0, 0, 2};
                Spawn(901, position.x, position.y,
                      direction, 1, trail, 3);
                speed.y = -70;
            }
        }
        if (sequence == 3) {
            position.x = action_values[0];
            float smoke[] = {0, 0, 3};
            Spawn(901, position.x, position.y + 100,
                  direction, -1, smoke, 3);
            if (IsLanding()) {
                StoryImpact(*this);
            }
        }
        if (sequence == 4 || sequence == 5) {
            if (g_Difficulty == 3 && BackAtWall(*this)) {
                gravity.y = speed.y = speed.x = 0;
                SetAction(721);
                SetSequence(3);
                collision_limit = 1;
                return;
            }
            speed.x += 0.1f;
            if (speed.x > 0) {
                speed.x = 0;
            }
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(6);
                return;
            }
        }
        AdvanceStory(*this);
        if (EnteredSequence(*this, 1)) {
            PlayCharacterSound(13);
            speed.x = 0;
            speed.y = 40;
        }
        return;
    case 721:
        if (sequence == 7) {
            CheckLedge();
        }
        AdvanceStory(*this);
        if (EnteredSequence(*this, 1)) {
            action_data[0] = 1;
            speed.x = -30;
            speed.y = RandomRange(12) + 10.0f;
            gravity.y = 0.3f;
            PlayCharacterSound(13);
        }
        if (EnteredSequence(*this, 4)) {
            action_values[2] = -Atan2(opponent->position.y - position.y,
                (opponent->position.x - position.x) * direction);
            if (action_values[2] < 10) {
                action_values[2] = 10;
            }
            if (action_values[2] > 70) {
                action_values[2] = 70;
            }
            // Story mode forces a horizontal pass after the normal aiming step.
            action_values[2] = 0;
            SetVelocity(action_values[2], 50);
            center.x = 0;
            center.y = 80;
            rotation.z = action_values[2];
            PlayCharacterSound(14);
            float trail[] = {rotation.z, 0, 9};
            Spawn(901, position.x, position.y, direction, 1, trail, 3);
            return;
        }
        if (sequence == 1 || sequence == 2) {
            speed.y -= gravity.y;
        }
        if (sequence == 2) {
            if (BackAtWall(*this)) {
                gravity.y = speed.y = speed.x = 0;
                NextSequence();
                return;
            }
            if (IsLanding()) {
                Stop();
                SetSequence(7);
                position.y = GroundHeight();
                return;
            }
        }
        if (sequence == 4) {
            float trail[3] = {0, 0, 10};
            Spawn(901, position.x + direction * 50, position.y + 80,
                  direction, -1, trail, 3);
            if (IsLanding()) {
                Reset();
                position.y = GroundHeight();
                speed.y = 0;
                SetSequence(7);
            }
            if ((WallDirection() == 1 && direction == -1) ||
                (WallDirection() == -1 && direction == 1)) {
                Reset();
                SetSequence(5);
                speed.x = -15;
                speed.y = 12;
                gravity.y = 0.5f;
                ShakeCamera(8);
                PlayCharacterSound(57);
                float wave[3];
                ImpactFan(*this, wave, true);
                return;
            }
        }
        if (sequence == 5 || sequence == 6) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(7);
                return;
            }
            speed.x += 0.1f;
            if (speed.x > 0) {
                speed.x = 0;
            }
        }
        return;
    case 730:
        if (FadeMist(*this)) {
            SetSequence(3);
            channels.alpha = 255;
            Stop();
            return;
        }
        UpdateMist(*this, 12, 18);
        return;
    case 731:
        if (FadeMist(*this)) {
            SetSequence(3);
            channels.alpha = 255;
            Stop();
            return;
        }
        UpdateMist(*this, 20, 12);
        return;
    case 740:
        if (sequence >= 1 && sequence <= 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(4);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        if (sequence == 1 && speed.y < 4) {
            NextSequence();
        }
        if (Advance()) {
            SetAction(741);
            direction = -1;
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = (640 - position.x) / 30 * direction;
            speed.y = 15;
            gravity.y = 1;
            ShowStoryCard(-1);
            story_card_captured = true;
            ResetCapture(*this);
        }
        return;
    case 741:
        if (sequence >= 1 && sequence <= 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(4);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        if (sequence == 1 || sequence == 2) {
            speed.y -= gravity.y;
            if (speed.y < 0) {
                speed.y = 0;
            }
            speed.x = (640 - position.x) / 20 * direction;
        }
        if (sequence == 2) {
            // Transitions process the first tick of the next phase immediately.
            if (action_data[0] == 0) {
                // All four difficulties use 60 ticks. Separate cases preserve
                // the original difficulty dispatch and ignore unknown values.
                switch (g_Difficulty) {
                case 3:
                    WaitForStorm(*this);
                    break;
                case 2:
                    WaitForStorm(*this);
                    break;
                case 1:
                    WaitForStorm(*this);
                    break;
                case 0:
                    WaitForStorm(*this);
                    break;
                }
            }
            if (action_data[0] == 1) {
                GatherStorm(*this);
            }
            if (action_data[0] == 2) {
                BreakStorm(*this);
            }
        }
        if (Advance()) {
            SetAction(741);
            TurnKeepingSpeed();
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = 0;
            speed.y = 15;
            gravity.y = 0.3f;
        }
        return;
    case 770:
        AdvanceStory(*this);
        if (!sequence && EnteredFrame(*this, 7)) {
            story_card_captured = true;
            ShowStoryCard(-1);
            ResetCapture(*this);
        }
        return;
    case 795:
        if (story::LandedDuringEntrance(*this)) {
            PlayCommonSound(30);
            SetSequence(1);
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceStory(*this);
        return;
    case 797:
        if (sequence <= 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                PlayCommonSound(30);
                SetSequence(3);
                position.y = GroundHeight();
                speed.y = 0;
                return;
            }
        }
        if (sequence == 3) {
            speed.x -= 0.75f;
            if (speed.x < 0) {
                speed.x = 0;
                position.x = 480;
            }
            if (position.x > 480) {
                position.x = 480;
            }
        }
        AdvanceOrIdle(*this);
        return;
    case 798:
        if (sequence <= 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                PlayCommonSound(30);
                SetSequence(3);
                position.y = GroundHeight();
                speed.y = 0;
                return;
            }
        }
        if (sequence == 3) {
            speed.x -= 0.75f;
            if (speed.x < 0) {
                speed.x = 0;
                position.x = 800;
            }
            if (position.x < 800) {
                position.x = 800;
            }
        }
        AdvanceStory(*this);
        return;
    default:
        UpdateCommonAction();
        return;
    }
    Advance();
}
