#include "fighters/suwako.h"

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/flight_update.h"
#include "fighters/spell_update.h"
#include "fighters/story_update.h"
#include <math.h>

// Keep the ordinary math overloads out of the inlined action handlers.
#pragma inline_depth(0)
#include "fighters/suwako_attacks.h"
#include "fighters/suwako_shots.h"
#include "fighters/suwako_skills.h"
#include "fighters/suwako_leaps.h"
#include "fighters/suwako_spells.h"
#include "fighters/suwako_capture.h"
#include "fighters/suwako_story.h"
#include "fighters/suwako_finale.h"
#include "fighters/suwako_motion.h"
#include "fighters/suwako_status.h"

using namespace action_update;
using namespace flight_update;
using namespace hit_update;
using namespace suwako_update;

void Suwako::Update() {
    center_x = 0;
    center_y = 106;
    if (control_mode == kStoryOpponent) {
        StoryDefense(*this);
    }
    GuardEffect(*this);
    UpdateCurse(*this);
    UpdateAttackBonus(*this);
    if (hit_stop || opponent->time_stop) {
        return;
    }

    switch (action) {
    case 0:
        CheckLedge();
        if (speed.x == 0) {
            preserve_speed = false;
        }
        BrakeOnGround(*this);
        break;

    case 1:
        CheckLedge();
        BrakeOnGround(*this);
        if (Advance() && !frame) {
            SetAction(2);
        }
        return;

    case 2:
        CheckLedge();
        if (input.vertical <= 0) {
            SetAction(3);
            return;
        }
        Advance();
        return;

    case 3:
        CheckLedge();
        BrakeOnGround(*this);
        if (Advance() && !frame) {
            SetAction(0);
        }
        return;

    case 4: {
        switch (sequence) {
        case 0:
            CheckLedge();
            SlowWalk(*this);
            if (input.vertical < 0) {
                TurnKeepingSpeed();
                int horizontal = direction * input.horizontal;
                if (horizontal > 0) {
                    return SetAction(Character::kJumpForward);
                }
                if (horizontal < 0) {
                    return SetAction(Character::kJumpBack);
                }
                return SetAction(Character::kJump);
            }
            break;
        case 1:
        case 2:
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                if (direction * input.horizontal > 0 && !input.vertical) {
                    SetSequence(0);
                } else {
                    SetSequence(3);
                }
                return;
            }
            break;
        case 3:
            CheckLedge();
            BrakeForward(*this, 0.35f);
            break;
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            PlayCharacterSound(15);
            speed.y = 8.5f;
            SetHorizontalSpeed(6);
            gravity.y = 0.5f;
        }
        return;
    }

    case 5: {
        CheckLedge();
        if (input.vertical < 0) {
            TurnKeepingSpeed();
            if (direction * input.horizontal > 0) {
                return SetAction(Character::kJumpForward);
            }
            if (direction * input.horizontal < 0) {
                return SetAction(Character::kJumpBack);
            }
            return SetAction(Character::kJump);
        }
        switch (sequence) {
        case 0:
            SlowWalk(*this);
            break;
        case 1:
            speed.x += 0.2f;
            if (speed.x > 0) {
                speed.x = 0;
            }
            break;
        case 2:
            speed.x += 0.75f;
            if (speed.x > 0) {
                speed.x = 0;
            }
            break;
        }
        if (Advance()) {
            if (direction * input.horizontal < 0 && !input.vertical) {
                SetSequence(1);
            } else {
                SetAction(Character::kIdle);
                return;
            }
        }
        if (EnteredSequence(*this, 1)) {
            PlayCharacterSound(16);
            SetHorizontalSpeed(-7);
        }
        return;
    }

    case 6:
        FrogJump(*this, 0, 17, 0.7f);
        return;

    case 7:
        FrogJump(*this, 6.5f, 15.5f, 0.65f);
        return;

    case 8:
        FrogJump(*this, -6.5f, 15.5f, 0.65f);
        return;

    case 9:
        if (gravity.y == 0) {
            gravity.y = 0.6f;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        break;

    case 10:
        CheckLedge();
        Stop();
        AdvanceOrIdle(*this);
        return;

    // An impact can change which opponent actions grant the skill 111 bonus.
    case 71:
        if (sequence == 1 && speed.y < 2) {
            NextSequence();
            return;
        }
        speed.y -= gravity.y;
        if (speed.y > 0) {
            speed.y -= gravity.y;
        }
        if (IsLanding()) {
            RollBonusCondition(*this);
            KnockDown(*this, true, 2);
            return;
        }
        if (action_data[0] > 0) {
            --action_data[0];
        }
        HitWall(*this, 1, true);
        Advance();
        return;
    case 72:
        if (sequence == 1 && speed.y < 2) {
            NextSequence();
            return;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            RollBonusCondition(*this);
            KnockDown(*this, false, 2);
            return;
        }
        HitWall(*this, 1, false);
        Advance();
        return;
    case 73:
        if (IsLanding()) {
            RollBonusCondition(*this);
            KnockDown(*this, false, 5);
            return;
        }
        Advance();
        if (EnteredSequence(*this, 1) && speed.y != 0) {
            SelectAirSequence(*this);
            return;
        }
        UpdateSpinTimer(*this);
        return;
    case 74:
        if (sequence == 1 && speed.y < 2) {
            NextSequence();
            return;
        }
        if (WallDirection() && (speed.x <= -25 || weather_bounce)) {
            RollBonusCondition(*this);
            ShortenBounceWeather(*this);
            SetAction(76);
            return;
        }
        if (WallDirection() && speed.x <= -15) {
            RollBonusCondition(*this);
            SetAction(78);
            return;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            RollBonusCondition(*this);
            KnockDown(*this, false, 2);
            return;
        }
        Advance();
        return;
    case 75:
        if (IsLanding()) {
            RollBonusCondition(*this);
            KnockDown(*this, false, 5);
            return;
        }
        if (WallDirection() && (speed.x <= -25 || weather_bounce)) {
            RollBonusCondition(*this);
            ShortenBounceWeather(*this);
            SetAction(76);
            return;
        }
        if (WallDirection() && speed.x <= -15) {
            RollBonusCondition(*this);
            SetAction(78);
            return;
        }
        Advance();
        if (EnteredSequence(*this, 1) && speed.y != 0) {
            SelectAirSequence(*this);
            return;
        }
        return;
    case 76:
        if (sequence > 0) {
            rotation.z -= 30;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            LandSpin(*this, false);
            return;
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            direction = -direction;
            speed.x = -3;
            speed.y = 10;
            gravity.y = 0.5f;
        }
        return;
    case 77:
        rotation.z -= 30;
        speed.y -= gravity.y;
        if (IsLanding()) {
            RollBonusCondition(*this);
            if (weather_bounce) {
                FinishBounce(*this, 89, true);
            } else {
                LandSpin(*this, true);
            }
            return;
        }
        Advance();
        return;
    case 78:
        speed.y -= gravity.y;
        if (IsLanding()) {
            PlayCommonSound(22);
            SaveImpact(*this);
            position.y = 0;
            SetAction(97);
            ShakeCamera(2);
            return;
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            direction = -direction;
            speed.x = -5;
            speed.y = 3;
            gravity.y = 0.5f;
        }
        return;
    case 88:
        if (IsLanding()) {
            RollBonusCondition(*this);
            SaveImpact(*this);
            position.y = GroundHeight();
            SetAction(89);
            ShakeCamera(5);
            PlayCommonSound(22);
            return;
        }
        Advance();
        if (EnteredSequence(*this, 1) && speed.y != 0) {
            SelectAirSequence(*this);
            return;
        }
        UpdateSpinTimer(*this);
        return;
    case 89:
        if (sequence > 0) {
            rotation.z -= 40;
            speed.y -= gravity.y;
            if (IsLanding()) {
                FinishBounce(*this, 97, false);
                return;
            }
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            speed.x = action_data[0] * 0.0025f;
            speed.y = -action_data[1] * 0.0025f;
            gravity.y = 0.25f;
            center.x = center_x;
            center.y = center_y;
        }
        return;
    case 99:
        EndKnockdown(*this);
        return;

    case 197:
        if (sequence == 2 && frame >= 10) {
            CheckLedge();
        } else {
            position.y = GroundHeight();
        }
        if (FinishWakeup(*this)) {
            return;
        }
        if (sequence == 2 && !frame_time && frame == 10) {
            FaceAfterWakeup(*this);
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = 25;
        }
        if (EnteredSequence(*this, 2)) {
            speed.x = 0;
        }
        return;
    case 198:
        if (sequence == 2 && frame >= 10) {
            CheckLedge();
        } else {
            position.y = GroundHeight();
        }
        if (FinishWakeup(*this)) {
            return;
        }
        if (sequence == 2 && !frame_time && frame == 10) {
            FaceAfterWakeup(*this);
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = -25;
        }
        if (EnteredSequence(*this, 2)) {
            speed.x = 0;
        }
        return;
    case 199:
        CheckLedge();
        if (FinishWakeup(*this)) {
            return;
        }
        if (!sequence && frame == 5 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        return;

    case 200:
        CheckLedge();
        if (Advance()) {
            SetAction(kIdle);
            Stop();
            return;
        }
        if (sequence == 1 &&
            ((direction * input.horizontal <= 0 && sequence_time >= 5) || sequence_time >= 25)) {
            NextSequence();
        }
        if (EnteredSequence(*this, 1)) {
            StartGroundDash(*this, false);
        }
        if (sequence == 2 && !frame_time && frame == 3) {
            SetHorizontalSpeed(0);
        }
        return;
    case 201:
        CheckLedge();
        if (Advance()) {
            SetAction(kIdle);
            Stop();
            return;
        }
        if (EnteredSequence(*this, 1)) {
            StartGroundDash(*this, true);
        }
        if (EnteredSequence(*this, 2)) {
            SetHorizontalSpeed(0);
        }
        return;

    case 202:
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
        Advance();
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(10.0f);
            speed.y = 3.0f;
            gravity.y = 0.35f;
            DashBurst(*this, 80, 110);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;

    case 203:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(kLand);
            return;
        }
        if (sequence < 3 && sequence > 0) {
            DashDust(*this, true);
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-10.0f);
            speed.y = 3.0f;
            gravity.y = 0.35f;
            BackDashBurst(*this, 120);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;

    case 204:
        CheckLedge();
        BrakeSlide(*this, 0.5f);
        if (Advance()) {
            SetAction(kIdle);
            preserve_speed = false;
        }
        return;

    case 206: {
        switch (sequence) {
        case 0:
            CheckLedge();
            SlowWalk(*this);
            break;
        case 1:
        case 2:
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(3);
                return;
            }
            break;
        case 3:
            CheckLedge();
            BrakeForward(*this, 0.35f);
            break;
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            PlayCharacterSound(15);
            speed.y = 4.5f;
            SetHorizontalSpeed(10);
            gravity.y = 0.5f;
            position.y += 80;
        }
        return;
    }
    case 207: {
        switch (sequence) {
        case 0:
            CheckLedge();
            SlowWalk(*this);
            break;
        case 1:
        case 2:
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(3);
                return;
            }
            break;
        case 3:
            CheckLedge();
            speed.x += 0.35f;
            if (speed.x > 0) {
                speed.x = 0;
            }
            break;
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            PlayCharacterSound(16);
            speed.y = 4.5f;
            SetHorizontalSpeed(-10);
            gravity.y = 0.5f;
            position.y += 80;
        }
        return;
    }
    case 208:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        FrogHighJump(*this);
        if (Advance()) {
            SetSequence(1);
            LaunchHighJump(*this, 0, 18.5, 0.55f, true);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            LaunchHighJump(*this, 0, 18.5, 0.55f, false);
        }
        return;
    case 209:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        FrogHighJump(*this);
        if (Advance()) {
            SetSequence(1);
            LaunchHighJump(*this, 8, 16, 0.65f, true);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            LaunchHighJump(*this, 8, 16, 0.65f, false);
        }
        return;
    case 210:
        if (!sequence || sequence == 4) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        FrogHighJump(*this);
        if (Advance()) {
            SetSequence(1);
            LaunchHighJump(*this, -10, 16, 0.65f, true);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            LaunchHighJump(*this, -10, 16, 0.65f, false);
        }
        return;
    case 211:
        if (!sequence || sequence == 4) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        FrogHighJump(*this);
        Advance();
        if (EnteredSequence(*this, 1)) {
            LaunchHighJump(*this, 3, 22.5, 0.85f, false);
        }
        return;
    case 212:
        if (!sequence || sequence == 4) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        FrogHighJump(*this);
        Advance();
        if (EnteredSequence(*this, 1)) {
            LaunchHighJump(*this, 10, 16, 0.7f, false);
        }
        return;

    case 214: {
        if (Advance()) {
            TurnKeepingSpeed();
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            Flap(*this);
        }
        if (EnteredSequence(*this, 2)) {
            gravity.y = 0.5f;
            TurnKeepingSpeed();
        }
        if (sequence == 1 && !frame_time) {
            PlayCommonSound(27);
        }
        if (((sequence == 1 && frame >= 5) || sequence == 2) && input.buttons[3] > 0 &&
            ((spirit >= 30 && weather == Character::kFreeGuardEscape) || spirit >= 60)) {
            if (input.horizontal * direction > 0) {
                action_values[1] = 1;
            }
            if (input.horizontal * direction < 0) {
                action_values[1] = -1;
            }
            if (input.horizontal * direction == 0) {
                action_values[1] = 0;
            }
            SetSequence(1);
            Flap(*this);
            return;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            position.y = GroundHeight();
            gravity.y = 0;
            speed.y = 0;
            if (sequence < 1) {
                SetAction(215);
                return;
            }
            SetAction(Character::kLand);
            Stop();
        }
        return;
    }
    case 215:
        CheckLedge();
        SlowWalk(*this);
        AdvanceOrIdle(*this);
        return;
    case 217:
        if (Advance()) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            PlayCommonSound(31);
        }
        if (EnteredSequence(*this, 6)) {
            SetAction(kFalling);
            return;
        }
        action_data[1] = static_cast<short>(Atan2(opponent->position.y + 100.0 - position.y,
                                                  (opponent->position.x - position.x) * direction));
        if (sequence == 5 || sequence == 6) {
            speed.y -= gravity.y;
        }
        if (sequence > 0 && sequence < 5) {
            Steer(*this, 0.25f, 0.75f);
            action_values[0] += 0.3f;
            if (action_values[0] > 12.0f) {
                action_values[0] = 12.0f;
            }
            if (weather == kFreeGuardEscape) {
                SpendSpirit(10, 1);
            } else {
                SpendSpirit(15, 60);
            }
            OrientSprite(*this);
            if (CanRecover(*this, 20)) {
                BeginRecovery(*this);
                return;
            }
        }
        LandFlight(*this);
        return;

    case 218:
        if (sequence >= 2) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                LandDive(*this, false);
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SpendSpirit(200, 60);
            speed.x = 0;
            speed.y = -25;
            gravity.y = 0.5f;
        }
        if (EnteredSequence(*this, 3)) {
            DashFromDive(*this);
        }
        return;
    case 219:
        if (sequence == 2 || sequence == 5) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                LandDive(*this, true);
                return;
            }
        }
        if (Advance()) {
            DashFromDive(*this);
            return;
        }
        if (sequence == 0 && !frame_time && frame == 2) {
            SpendSpirit(200, 60);
            speed.x = 15;
            speed.y = -10;
            gravity.y = 0.75f;
        }
        if (EnteredSequence(*this, 3)) {
            DashFromDive(*this);
            return;
        }
        if (sequence == 3 && !frame_time && frame == 2) {
            SpendSpirit(200, 60);
            speed.x = -15;
            speed.y = -10;
            gravity.y = 0.75f;
        }
        return;

    case 220:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        FrogHighJump(*this);
        Advance();
        if (EnteredSequence(*this, 1)) {
            LaunchHighJump(*this, 0, 18.5, 0.55f, false);
        }
        return;
    case 221:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        FrogHighJump(*this);
        Advance();
        if (EnteredSequence(*this, 1)) {
            LaunchHighJump(*this, 10, 18, 0.85f, false);
        }
        return;
    case 222:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        FrogHighJump(*this);
        Advance();
        if (EnteredSequence(*this, 1)) {
            LaunchHighJump(*this, -8, 16, 0.65f, false);
        }
        return;
    case 223:
        CheckLedge();
        preserve_speed = true;
        Advance();
        if (EnteredSequence(*this, 1) && !action_data[0]) {
            SetHorizontalSpeed(6.0f);
            DashBurst(*this, 80, 80);
        }
        if (sequence == 1) {
            DashDust(*this, false);
            ++action_data[0];
            if ((direction * input.horizontal <= 0 && action_data[0] > 15) || action_data[0] > 45) {
                SetAction(204);
            }
        }
        return;

    case 224:
        if (!sequence || sequence == 3) {
            CheckLedge();
        }
        if (sequence == 3) {
            speed.x += 2.0;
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
                speed.y = 0;
                gravity.y = 0;
                position.y = GroundHeight();
                SetSequence(3);
                return;
            }
        }
        if (Advance()) {
            SetAction(kIdle);
            speed.x = 0;
            gravity.y = 0;
            return;
        }
        if (EnteredSequence(*this, 1)) {
            PlayCharacterSound(16);
            SetHorizontalSpeed(-12.0f);
            speed.y = 4.0f;
            gravity.y = 0.5f;
            BackDashBurst(*this, 80);
        }
        return;

    case 225:
        if (sequence >= 1) {
            speed.y -= gravity.y;
        }
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(kLand);
            return;
        }
        if (sequence >= 2) {
            DashDust(*this, true);
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-9.0f);
            speed.y = 3.0f;
            gravity.y = 0.35f;
            BackDashBurst(*this, 120);
        }
        return;

    case 226:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(kLand);
            return;
        }
        if (sequence == 1) {
            DashDust(*this, false);
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            action_data[0] = 0;
            SetHorizontalSpeed(9.0f);
            speed.y = 3.0f;
            gravity.y = 0.35f;
            DashBurst(*this, 80, 110);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;

    // Normal attacks
    case 300:
    case 330:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (preserve_speed) {
            BrakeSlide(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 2)) {
            PlayCommonSound(27);
            preserve_speed = false;
        }
        return;
    case 301: {
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (!input.buttons[0]) {
            charging = 0;
        }
        if (preserve_speed) {
            BrakeSlide(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 4)) {
                if (charging) {
                    CreateEffect(62, position.x + 21 * direction, position.y + 50, direction, 1);
                    NextSequence();
                    return;
                }
                SpawnImpact(*this, 1);
                ShakeCamera(3);
                PlayCharacterSound(10);
            }
            if (EnteredFrame(*this, 5)) {
                PlayCommonSound(29);
                preserve_speed = false;
            }
        } else {
            if (EnteredFrame(*this, 1)) {
                float params[3] = {0, 0, 15};
                Spawn(989, position.x - 50 * direction, position.y, direction, 1, params, 3);
                ShakeCamera(10);
                PlayCharacterSound(10);
            }
            if (EnteredFrame(*this, 2)) {
                PlayCommonSound(29);
                preserve_speed = false;
            }
        }
        return;
    }
    case 302:
        RisingStrike(*this);
        return;
    case 303:
        CheckLedge();
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (!sequence && EnteredFrame(*this, 5)) {
            PlayCharacterSound(3);
            float params[3] = {0, 0, 12};
            Spawn(989, position.x + direction * attack_frame->effect_x,
                  position.y - attack_frame->effect_y, direction, 1, params, 3);
        }
        return;
    case 304:
        BurrowStrike(*this);
        return;
    case 305:
        if (frame <= 4) {
            CheckLedge();
        }
        if (Advance()) {
            SetAction(306);
        }
        if (EnteredFrame(*this, 5)) {
            speed.y = 6;
            gravity.y = 0.5f;
        }
        return;
    case 306:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        RepeatAirHit(*this);
        if (EnteredFrame(*this, 4)) {
            speed.y *= 0.5f;
            gravity.y = 0.1f;
        }
        if (EnteredFrame(*this, 11)) {
            gravity.y = 0.5f;
        }
        return;
    case 307: {
        if (sequence == 0) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                if (action_data[1] == 1) {
                    SetSequence(2);
                    SetHorizontalSpeed(7);
                } else {
                    SetSequence(1);
                }
                return;
            }
        }
        if (Advance()) {
            SetAction(200, 1);
            SetHorizontalSpeed(7);
            PlayCharacterSound(19);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(Character::kIdle);
            return;
        }
        if (sequence == 0) {
            if (collision != AttackObject::kNoContact) {
                action_data[1] = 1;
            }
            if (!frame_time && (frame == 7 || frame == 9 || frame == 11 || frame == 13)) {
                PlayCommonSound(28);
                collision = AttackObject::kNoContact;
            }
            if (EnteredFrame(*this, 5)) {
                speed.x += 7;
                gravity.y = 0.1f;
            }
            if (EnteredFrame(*this, 16)) {
                PlayCommonSound(29);
                collision_limit = 1;
                collision = AttackObject::kNoContact;
            }
            if (EnteredFrame(*this, 18)) {
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 308:
        SurfaceStrike(*this);
        return;
    case 309:
        if (sequence == 1) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(1);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
        }
        if (!sequence && EnteredFrame(*this, 6)) {
            gravity.y = 0.75f;
            speed.x = 2;
            speed.y = 8.5f;
            PlayCommonSound(29);
            float params[3] = {0, 0, 11};
            Spawn(989, position.x, GroundHeight(), direction, 1, params, 3);
        }
        return;
    case 310:
        if (sequence == 2) {
            BrakeForward(*this, 1);
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                position.y = GroundHeight();
                speed.y = 0;
                gravity.y = 0;
                collision = kHitContact;
            }
        }
        if (Advance()) {
            if (input.vertical > 0) {
                SetAction(kCrouching);
            } else {
                SetAction(3);
            }
            return;
        }
        if (!sequence && EnteredFrame(*this, 7)) {
            PlayCommonSound(29);
        }
        return;
    case 320:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 2)) {
            PlayCommonSound(27);
            preserve_speed = false;
        }
        return;
    case 321:
        if (sequence >= 1) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                SetAction(kLand);
                position.y = GroundHeight();
                return;
            }
        } else {
            CheckLedge();
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            speed.x = 8;
            speed.y = 7.5f;
            gravity.y = 0.35f;
        }
        if (sequence == 1) {
            RepeatAirHit(*this);
        }
        return;
    case 322:
        if (sequence == 2 || sequence == 4 || sequence == 5) {
            CheckLedge();
        }
        if (sequence == 3) {
            position.y = GroundHeight();
        }
        if (CheckAttackTransition(true)) {
            return;
        }
        if (position.y > GroundHeight()) {
            speed.y -= gravity.y;
        }
        if (speed.y < 0 && sequence < 2 && IsLanding()) {
            SetSequence(2);
            Stop();
            position.y = GroundHeight();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 3)) {
            speed.x = 4;
        }
        if (EnteredSequence(*this, 4)) {
            speed.x = 0;
        }
        if (!sequence && EnteredFrame(*this, 4)) {
            speed.x = 10;
            speed.y = 5;
            gravity.y = 0.75f;
        }
        if (EnteredSequence(*this, 1)) {
            collision_limit = 1;
            collision = kNoContact;
        }
        return;
    case 331:
        CheckLedge();
        ForwardLeafStrike(*this);
        return;
    case 332:
        if ((!sequence && frame <= 4) || sequence == 2 || sequence == 4 || sequence == 5) {
            CheckLedge();
        }
        if (sequence == 3) {
            position.y = GroundHeight();
        }
        if (position.y > GroundHeight()) {
            speed.y -= gravity.y;
        }
        if (speed.y < 0 && sequence < 2 && IsLanding()) {
            SetSequence(2);
            Stop();
            position.y = GroundHeight();
            SpawnImpact(*this, 13);
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 3)) {
            SetAction(200);
            SetSequence(1);
            SetHorizontalSpeed(9);
            return;
        }
        if (EnteredSequence(*this, 4)) {
            speed.x = 0;
        }
        if (!sequence && EnteredFrame(*this, 5)) {
            speed.x = 15;
            speed.y = 6;
            gravity.y = 0.75f;
        }
        return;

    // Shots
    case 400:
        CheckLedge();
        if (!input.buttons[1]) {
            charging = 0;
        }
        ScatterVolley(*this, false, false);
        if (Advance()) {
            SetAction(kIdle);
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4) && charging) {
                ChargeFlash(*this);
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 6)) {
                StartScatter(*this, false, false);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 2)) {
            StartScatter(*this, false, false);
        }
        return;
    case 401:
        if (sequence <= 2 || sequence == 5) {
            CheckLedge();
        } else if (ShotLanding(*this, 5, false)) {
            return;
        }
        if (!input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            if (charging) {
                action_data[0] = 1;
                ChargeFlash(*this);
            } else {
                NextSequence();
                return;
            }
        }
        if (sequence == 1) {
            if ((sequence_time >= 15 && !charging) || sequence_time >= 45) {
                NextSequence();
                return;
            }
            if (sequence_time == 30) {
                action_data[0] = 2;
                ChargeFlash(*this);
            }
        }
        if (EnteredSequence(*this, 3)) {
            ShotLift(*this);
        }
        if (sequence == 3 && EnteredFrame(*this, 1)) {
            SpendShot(*this);
            HeavyShot(*this, -15, -60);
        }
        return;
    case 402:
        CheckLedge();
        if (!input.buttons[1]) {
            charging = 0;
        }
        ScatterVolley(*this, true, false);
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kCrouching);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4) && charging) {
                ChargeFlash(*this);
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 6)) {
                StartScatter(*this, true, false);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 2)) {
            StartScatter(*this, true, false);
        }
        return;
    case 403:
        if (sequence == 0 || sequence == 2) {
            CheckLedge();
        } else if (ShotLanding(*this, 2)) {
            return;
        }
        if (!input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 2)) {
            SetAction(kFalling);
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = 3;
            speed.y = 15;
            gravity.y = 0.75f;
        }
        if (sequence == 1 && EnteredFrame(*this, 5)) {
            SpendShot(*this);
            HeavyShot(*this, 75, 20, true);
            speed.x = -3;
            speed.y = 8.5f;
            gravity.y = 0.5f;
        }
        return;
    case 404:
        if (!input.buttons[1]) {
            charging = 0;
        }
        if (sequence == 2) {
            CheckLedge();
        } else if (ShotLanding(*this, 2)) {
            return;
        }
        ScatterVolley(*this, false, true);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kFalling);
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4) && charging) {
                ChargeFlash(*this);
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 6)) {
                StartScatter(*this, false, true);
            }
            if (EnteredFrame(*this, 8)) {
                gravity.y = 0.5f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 2)) {
                StartScatter(*this, false, true);
            }
            if (EnteredFrame(*this, 5)) {
                gravity.y = 0.5f;
            }
        }
        return;
    case 405: {
        if (sequence == 3) {
            CheckLedge();
        } else if (ShotLanding(*this, 3)) {
            return;
        }
        if (!input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
        }
        if (EnteredSequence(*this, 1)) {
            if (charging) {
                action_data[0] = 1;
                ChargeFlash(*this);
            } else {
                ShotLift(*this);
                NextSequence();
                return;
            }
        }
        if (sequence == 1) {
            if ((sequence_time >= 15 && !charging) || sequence_time >= 45) {
                ShotLift(*this);
                NextSequence();
                return;
            }
            if (sequence_time == 30) {
                action_data[0] = 2;
                ChargeFlash(*this);
            }
        }
        if (sequence == 2 && EnteredFrame(*this, 3)) {
            SpendShot(*this);
            HeavyShot(*this, 20, -60);
        }
        return;
    }
    case 406: {
        if (sequence == 3) {
            CheckLedge();
        } else if (ShotLanding(*this, 3)) {
            return;
        }
        if (!input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
        }
        if (EnteredSequence(*this, 1)) {
            if (charging) {
                action_data[0] = 1;
                ChargeFlash(*this);
            } else {
                NextSequence();
                return;
            }
        }
        if (sequence == 1) {
            if ((sequence_time >= 15 && !charging) || sequence_time >= 45) {
                NextSequence();
                return;
            }
            if (sequence_time == 30) {
                action_data[0] = 2;
                ChargeFlash(*this);
            }
        }
        if (sequence == 2 && EnteredFrame(*this, 2)) {
            SpendShot(*this);
            if (speed.x > -3) {
                speed.x -= 3;
                if (speed.x < -3) {
                    speed.x = -3;
                }
            }
            speed.y = 8.5f;
            gravity.y = 0.5f;
            HeavyShot(*this, 75, 30);
        }
        return;
    }
    case 408:
        if (sequence == 0 || sequence == 3) {
            CheckLedge();
        }
        if (Advance()) {
            SetAction(kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SpawnImpact(*this, 5);
            speed.x = 4;
            speed.y = 15;
            gravity.y = 0.75f;
            PlayCommonSound(29);
        }
        if (sequence == 1 || sequence == 2) {
            ShotLanding(*this, 3, false);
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
        if (!input.buttons[2]) {
            charging = 0;
        }
        if (action_data[0] > 0) {
            ++action_data[0];
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4) && charging) {
                ChargeFlash(*this);
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 8)) {
                FireGroundShot(*this, false);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 5)) {
            FireGroundShot(*this, true);
        }
        return;
    case 411:
        if (sequence <= 2 || sequence == 5) {
            CheckLedge();
        } else if (ShotLanding(*this, 5)) {
            return;
        }
        if (!input.buttons[2]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            if (charging) {
                ChargeFlash(*this);
                action_data[0] = 1;
            } else {
                NextSequence();
                return;
            }
        }
        if (EnteredSequence(*this, 3)) {
            {
                speed.x = 3;
                speed.y = 7.5f;
                gravity.y = 0.3f;
                collision = AttackObject::kHitContact;
                SpendSpirit(200, 60);
                GainCardGauge(50);
                PlayCharacterSound(5);
                float params[3] = {-45, 25.5f, 0};
                ShotAtAnchor(*this, 809, params, 3);
                if (action_data[0] == 1) {
                    ShakeCamera(8);
                    RandomHeavyShot(*this, params, true);
                    RandomHeavyShot(*this, params, false);
                    params[2] = 2;
                    RandomHeavyShot(*this, params, false);
                    RandomHeavyShot(*this, params, false);
                    RandomHeavyShot(*this, params, false);
                }
            }
        }
        if (EnteredSequence(*this, 5)) {
            SetAction(kFalling);
        }
        return;
    case 412: {
        CheckLedge();
        if (!input.buttons[2]) {
            charging = 0;
        }
        if (sequence <= 1) {
            if (action_data[0] % 5 == 0 && action_data[0] <= 60) {
                float params[3];
                params[0] = static_cast<float>(RandomRange(360));
                params[1] = static_cast<float>(RandomRange(125));
                params[1] += 75;
                params[2] = static_cast<float>(RandomRange(100) >= 50);
                ShotAtAnchor(*this, 806, params, 3);
            }
            ++action_data[0];
            if (sequence == 1) {
                if (sequence_time % 20 == 0) {
                    PlayCharacterSound(4);
                }
                if (sequence_time >= 60 || (!charging && sequence_time >= 0)) {
                    NextSequence();
                    return;
                }
            }
        }
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (sequence == 2) {
            if (EnteredFrame(*this, 1)) {
                PlayCharacterSound(5);
                release_orbiting_shots = true;
                collision = AttackObject::kHitContact;
                SpendSpirit(200, 60);
                GainCardGauge(50);
            }
        }
        return;
    }
    case 414: {
        if (sequence == 3) {
            CheckLedge();
        } else if (ShotLanding(*this, 3)) {
            return;
        }
        if (!input.buttons[2]) {
            charging = 0;
        }
        if (sequence <= 1) {
            if (action_data[0] % 5 == 0 && action_data[0] <= 60) {
                float params[3];
                params[0] = static_cast<float>(RandomRange(360));
                params[1] = static_cast<float>(RandomRange(125));
                params[1] += 75;
                params[2] = static_cast<float>(RandomRange(100) >= 50);
                ShotAtAnchor(*this, 806, params, 3);
            }
            ++action_data[0];
        }
        if (sequence == 1) {
            if (sequence_time % 20 == 0) {
                PlayCharacterSound(4);
            }
            if (sequence_time >= 60 || (!charging && sequence_time >= 0)) {
                NextSequence();
                return;
            }
        }
        if (Advance()) {
            SetAction(kIdle);
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
            return;
        }
        if (sequence == 2) {
            if (EnteredFrame(*this, 1)) {
                PlayCharacterSound(5);
                release_orbiting_shots = true;
                collision = AttackObject::kHitContact;
                SpendSpirit(200, 60);
                GainCardGauge(50);
            }
            if (EnteredFrame(*this, 10)) {
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 415: {
        if (sequence == 1) {
            CheckLedge();
        } else if (ShotLanding(*this, 1)) {
            return;
        }
        StreamShots(*this);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 6)) {
                PlayCharacterSound(6);
                collision = AttackObject::kHitContact;
                SpendSpirit(200, 60);
                GainCardGauge(50);
                action_data[0] = 1;
                sequence_time = 0;
                gravity.y = 0.05f;
                speed.y = 1;
                TrackOpponent(45, -45);
            }
            if (frame >= 6 && frame <= 16 && sequence_time % 2 == 0) {
                speed.x -= 2;
                if (speed.x < -8) {
                    speed.x = -8;
                }
            }
            if (EnteredFrame(*this, 17)) {
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 416:
        if (sequence >= 2) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                {
                    collision = AttackObject::kHitContact;
                    SpendSpirit(200, 60);
                    GainCardGauge(50);
                    SetSequence(2);
                    PlayCharacterSound(8);
                    ShakeCamera(8);
                    position.y = GroundHeight();
                    Stop();
                    float params[4];
                    params[0] = 0;
                    params[1] = 0;
                    params[2] = 3;
                    Spawn(807, position.x, position.y, direction, -1, params, 3);
                    for (int i = 0; i < 6; ++i) {
                        params[0] = static_cast<float>(RandomRange(20));
                        params[0] = -80 - params[0];
                        params[1] = static_cast<float>(RandomRange(15));
                        params[1] += 10;
                        params[2] = 2;
                        params[3] = static_cast<float>(RandomRange(7)) * 0.1f + 0.8f;
                        Spawn(807, position.x, position.y, direction, 1, params, 4);
                    }
                    params[2] = 0;
                    SpawnSplashPair(*this, params, -85, 30);
                    SpawnSplashPair(*this, params, -78, 25);
                    SpawnSplashPair(*this, params, -70, 22.5f);
                }
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            speed.x = 0;
            speed.y = -25;
            gravity.y = 0.5f;
        }
        return;
    case 418:
        CheckLedge();
        if (frame >= 5) {
            speed.x -= 0.35f;
            if (frame <= 17) {
                if (speed.x < 6) {
                    speed.x = 6;
                }
            } else if (speed.x < 0) {
                speed.x = 0;
            }
        }
        if (!sequence && EnteredFrame(*this, 10)) {
            collision = kHitContact;
        }
        StreamShots(*this);
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 10)) {
            PlayCharacterSound(6);
            GainCardGauge(30);
            action_data[0] = 1;
            aim_angle = 20;
        }
        return;

    // The ground and light air variants share their exit with earlier
    // landing actions. Keep the SetAction calls in the switch for VC8.
    case 500: {
        if (sequence == 0 || sequence == 4) {
            CheckLedge();
        }
        skill_index = 0;
        if (sequence == 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                NextSequence();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 4)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            RingOfWater(*this, false);
        }
        if (sequence == 2) {
            if (sequence_time >= 15) {
                speed.y -= 1;
                if (speed.y < 0) {
                    speed.y = 0;
                }
            }
            if (sequence_time >= 30) {
                NextSequence();
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 501: {
        if (sequence == 0 || sequence == 4) {
            CheckLedge();
        }
        skill_index = 0;
        if (sequence == 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                NextSequence();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 4)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            RingOfWater(*this, false);
        }
        if (sequence == 2) {
            if (sequence_time >= 40) {
                speed.y *= 0.25f;
                NextSequence();
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 502: {
        if (input.buttons[1] <= 0) {
            charging = 0;
        }
        // Even on touchdown these two actions advance the landing animation.
        LandSkill(*this, 5);
        skill_index = 0;
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 3)) {
            RingOfWater(*this, true);
        }
        if (EnteredSequence(*this, 5)) {
            SetAction(kFalling);
            return;
        }
        if (sequence == 1) {
            ++action_data[0];
            if ((sequence_time >= 5 && !charging) || sequence_time >= 60) {
                NextSequence();
                return;
            }
        }
        if (sequence == 3 && sequence_time >= 30) {
            NextSequence();
            return;
        }
        if (sequence == 4 && EnteredFrame(*this, 3)) {
            gravity.y = 0.5f;
        }
        return;
    }
    case 503:
        HeavyAirRing(*this);
        return;
    case 505:
        Skill104(*this, 3, false);
        return;
    case 506:
        Skill104(*this, 6, false);
        return;
    case 507:
        Skill104(*this, 3, true);
        return;
    case 508:
        Skill104(*this, 6, true);
        return;
    case 510:
        Spray(*this, false, false);
        return;
    case 511:
        Spray(*this, true, false);
        return;
    case 512:
        Spray(*this, false, true);
        return;
    case 513:
        Spray(*this, true, true);
        return;
    case 520: {
        CheckLedge();
        skill_index = 1;
        if (Advance()) {
            SetSequence(2);
            return;
        }
        if (sequence == 1 && sequence_time >= 6) {
            NextSequence();
            return;
        }
        if (sequence == 2 && EnteredFrame(*this, 1)) {
            float params[3] = {0, 0, 12};
            ShotAtAnchor(*this, 815, params, 3);
            CreateEffect(2, position.x + direction * attack_frame->effect_x,
                         position.y - attack_frame->effect_y, direction, 1);
        }
        if (EnteredSequence(*this, 3)) {
            StartColumn(*this);
        }
        if (sequence == 3) {
            RepeatSkillHit(*this, 8);
            if (sequence_time >= 36) {
                NextSequence();
                return;
            }
        }
        if (sequence == 4 && sequence_time >= 15) {
            NextSequence();
            return;
        }
        if (EnteredSequence(*this, 6)) {
            SetAction(Character::kIdle);
        }
        return;
    }
    case 522: {
        CheckLedge();
        skill_index = 1;
        if (Advance()) {
            SetSequence(2);
            return;
        }
        if (sequence == 1 && sequence_time >= 2) {
            NextSequence();
            return;
        }
        if (sequence == 2 && EnteredFrame(*this, 1)) {
            float params[3] = {0, 0, 12};
            ShotAtAnchor(*this, 815, params, 3);
            CreateEffect(2, position.x + direction * attack_frame->effect_x,
                         position.y - attack_frame->effect_y, direction, 1);
        }
        if (sequence == 3) {
            RepeatSkillHit(*this, 8);
            if (sequence_time >= 36) {
                NextSequence();
                return;
            }
        }
        if (EnteredSequence(*this, 3)) {
            StartColumn(*this);
        }
        if (sequence == 4 && sequence_time >= 15) {
            NextSequence();
            return;
        }
        if (EnteredSequence(*this, 6)) {
            SetAction(Character::kCrouching);
        }
        return;
    }
    case 525: {
        if (sequence == 3) {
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
        skill_index = 5;
        if (sequence == 0 && skill_levels[5] >= 3) {
            strike_immunity = 2;
        }
        if (sequence == 1) {
            if (sequence_time % 8 == 0) {
                PlayCharacterSound(31);
            }
            action_values[0] *= 0.92f;
            if (action_values[0] <= 2) {
                action_values[0] = 2;
            }
            SetVelocity(-70, action_values[0]);
            RepeatSkillHit(*this, 4);
            if (sequence_time >= 30) {
                NextSequence();
                gravity.y = 0.5f;
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            strike_immunity = 0;
            float params[3] = {0, 0, 0};
            Spawn(816, position.x + direction * attack_frame->effect_x,
                  position.y - attack_frame->effect_y, direction, -1, params, 3);
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence && EnteredFrame(*this, 1)) {
            SpendSpirit(200, 120);
            GainCardGauge(50);
            action_values[0] = 12.5f;
            SetVelocity(-70, 12.5f);
        }
        return;
    }
    case 526: {
        if (sequence == 3) {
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
        skill_index = 5;
        if (sequence == 0 && skill_levels[5] >= 3) {
            strike_immunity = 2;
        }
        if (sequence == 1) {
            if (sequence_time % 8 == 0) {
                PlayCharacterSound(31);
            }
            action_values[0] *= 0.95f;
            if (action_values[0] <= 2) {
                action_values[0] = 2;
            }
            SetVelocity(-30, action_values[0]);
            RepeatSkillHit(*this, 4);
            if (sequence_time >= 40) {
                NextSequence();
                gravity.y = 0.5f;
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            strike_immunity = 0;
            float params[3] = {0, 0, 0};
            Spawn(816, position.x + direction * attack_frame->effect_x,
                  position.y - attack_frame->effect_y, direction, -1, params, 3);
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence && EnteredFrame(*this, 1)) {
            SpendSpirit(200, 120);
            GainCardGauge(50);
            action_values[0] = 12.5f;
            SetVelocity(-30, 12.5f);
        }
        return;
    }
    case 527: {
        if (sequence == 3) {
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
        skill_index = 5;
        if (sequence == 1) {
            if (sequence_time % 8 == 0) {
                PlayCharacterSound(31);
            }
            RepeatSkillHit(*this, 4);
            if (sequence_time >= 30) {
                NextSequence();
                gravity.y = 0.5f;
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            float params[3] = {0, 0, 0};
            Spawn(816, position.x + direction * attack_frame->effect_x,
                  position.y - attack_frame->effect_y, direction, -1, params, 3);
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence && EnteredFrame(*this, 1)) {
            SpendSpirit(200, 120);
            GainCardGauge(50);
        }
        return;
    }
    case 528: {
        if (sequence == 3) {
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
        skill_index = 5;
        if (sequence == 1) {
            if (sequence_time % 8 == 0) {
                PlayCharacterSound(31);
            }
            RepeatSkillHit(*this, 4);
            if (sequence_time >= 45) {
                NextSequence();
                gravity.y = 0.5f;
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            float params[3] = {0, 0, 0};
            Spawn(816, position.x + direction * attack_frame->effect_x,
                  position.y - attack_frame->effect_y, direction, -1, params, 3);
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence && EnteredFrame(*this, 1)) {
            SpendSpirit(200, 120);
            GainCardGauge(50);
        }
        return;
    }
    case 532: {
        if (sequence == 3) {
            CheckLedge();
        } else if (ShotLanding(*this, 3)) {
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
        }
        if (EnteredSequence(*this, 1)) {
            PlayCharacterSound(32);
            float params[4] = {-30, 15, 0, static_cast<float>(sequence_time * 6)};
            EmitRadialShot(*this, params);
            if (skill_levels[9] >= 2) {
                params[0] = -45;
                EmitRadialShot(*this, params);
            }
            params[0] = -150;
            EmitRadialShot(*this, params);
            if (skill_levels[9] >= 2) {
                params[0] = -165;
                EmitRadialShot(*this, params);
            }
            params[0] = 60;
            EmitRadialShot(*this, params);
            if (skill_levels[9] >= 4) {
                params[0] = 45;
                EmitRadialShot(*this, params);
            }
            params[0] = 120;
            EmitRadialShot(*this, params);
            if (skill_levels[9] >= 4) {
                params[0] = 135;
                EmitRadialShot(*this, params);
            }
            collision = AttackObject::kHitContact;
            SpendSpirit(200, 120);
            GainCardGauge(50);
        }
        if (sequence == 2 && EnteredFrame(*this, 2)) {
            gravity.y = 0.5f;
        }
        return;
    }
    case 533: {
        if (sequence == 3) {
            CheckLedge();
        } else if (ShotLanding(*this, 3)) {
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
        }
        if (EnteredSequence(*this, 1)) {
            PlayCharacterSound(32);
            float params[4] = {-30, 30, 0, static_cast<float>(sequence_time * 6)};
            EmitRadialShot(*this, params);
            if (skill_levels[9] >= 2) {
                params[0] = -45;
                EmitRadialShot(*this, params);
            }
            params[0] = -150;
            EmitRadialShot(*this, params);
            if (skill_levels[9] >= 2) {
                params[0] = -165;
                EmitRadialShot(*this, params);
            }
            params[0] = 60;
            EmitRadialShot(*this, params);
            if (skill_levels[9] >= 4) {
                params[0] = 45;
                EmitRadialShot(*this, params);
            }
            params[0] = 120;
            EmitRadialShot(*this, params);
            if (skill_levels[9] >= 4) {
                params[0] = 135;
                EmitRadialShot(*this, params);
            }
            collision = AttackObject::kHitContact;
            SpendSpirit(200, 120);
            GainCardGauge(50);
        }
        if (sequence == 2 && EnteredFrame(*this, 2)) {
            gravity.y = 0.5f;
        }
        return;
    }
    case 540:
        Leap(*this, false, 10);
        return;
    case 541:
        Leap(*this, false, 15);
        return;
    case 542:
        Leap(*this, true, 7.5f);
        return;
    case 543:
        Leap(*this, true, 12.5f);
        return;
    case 545:
        if (sequence != 0 && sequence != 4) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(4);
                return;
            }
        } else {
            CheckLedge();
        }
        skill_index = 6;
        if (sequence == 2 && speed.y < 0) {
            NextSequence();
            return;
        }
        SpringAnimation(*this, false, false);
        return;
    case 546:
        if (sequence != 0 && sequence != 4) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(4);
                return;
            }
        } else {
            CheckLedge();
        }
        skill_index = 6;
        if (sequence == 2 && speed.y < 0) {
            NextSequence();
            return;
        }
        SpringAnimation(*this, false, true);
        return;
    case 547:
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
        skill_index = 6;
        if (sequence == 1) {
            action_values[0] += (position.y + 100 - action_values[0]) * 0.15f;
            if ((sequence_time >= 10 && fabs(action_values[0] - position.y - 100) <= 20) ||
                sequence_time >= 40) {
                NextSequence();
                return;
            }
        }
        SpringAnimation(*this, true, false);
        return;
    case 548:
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
        skill_index = 6;
        if (sequence == 1) {
            action_values[0] += (position.y + 100 - action_values[0]) * 0.15f;
            if ((sequence_time >= 10 && fabs(action_values[0] - position.y - 100) <= 20) ||
                sequence_time >= 40) {
                NextSequence();
                return;
            }
        }
        SpringAnimation(*this, true, true);
        return;
    case 550: {
        if (sequence <= 1 || sequence == 4) {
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
        skill_index = 10;
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 3)) {
            if (!action_data[0]) {
                GainCardGauge(50);
                SpendSpirit(200, 120);
            }
            speed.x = 9.0f;
            float params[3] = {0, 0, 2};
            Spawn(822, position.x, position.y, direction, 1, params, 3);
            for (float i = 0; i < 10; ++i) {
                params[0] = i * 36 + static_cast<float>(RandomRange(10));
                params[1] = static_cast<float>(RandomRange(20));
                params[1] += 10;
                params[2] = 2;
                Spawn(989, position.x + 100 * direction, position.y, direction,
                      1 - 2 * (Sin(params[0]) > 0), params, 3);
            }
        }
        if (sequence == 1) {
            if (!sequence_time) {
                PlayCharacterSound(43);
            }
            if (collision != AttackObject::kNoContact && collision_limit > 0) {
                if (++action_data[1] >= 6) {
                    action_data[1] = 0;
                    collision = AttackObject::kNoContact;
                }
            }
            if (sequence_time >= 24) {
                NextSequence();
                speed.x = -5;
                speed.y = 7.5f;
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 551: {
        if (sequence <= 1 || sequence == 4) {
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
        skill_index = 10;
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 3)) {
            if (!action_data[0]) {
                GainCardGauge(50);
                SpendSpirit(200, 120);
            }
            speed.x = 12.5f;
            float params[3] = {0, 0, 2};
            Spawn(822, position.x, position.y, direction, 1, params, 3);
            for (float i = 0; i < 10; ++i) {
                params[0] = i * 36 + static_cast<float>(RandomRange(10));
                params[1] = static_cast<float>(RandomRange(20));
                params[1] += 10;
                params[2] = 2;
                Spawn(989, position.x + 100 * direction, position.y, direction,
                      1 - 2 * (Sin(params[0]) > 0), params, 3);
            }
        }
        if (sequence == 1) {
            if (!sequence_time) {
                PlayCharacterSound(43);
            }
            if (collision != AttackObject::kNoContact && collision_limit > 0) {
                if (++action_data[1] >= 6) {
                    action_data[1] = 0;
                    collision = AttackObject::kNoContact;
                }
            }
            if (sequence_time >= 40) {
                NextSequence();
                speed.x = -5;
                speed.y = 7.5f;
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 552:
        AirRushStart(*this, 550);
        return;
    case 553:
        AirRushStart(*this, 551);
        return;
    case 560:
        CurseShot(*this, false, false, true);
        return;
    case 561:
        CurseShot(*this, true, false, false);
        return;
    case 562:
        CurseShot(*this, false, true, false);
        return;
    case 563:
        CurseShot(*this, true, true, false);
        return;
    case 565:
        ChargeCurse(*this, 1);
        return;
    case 566:
        ChargeCurse(*this, 2);
        return;
    case 567:
        JumpCurse(*this, 4, 8);
        return;
    case 568:
        JumpCurse(*this, 5, 14);
        return;
    case 570:
        BonusOrbs(*this, false, false);
        return;
    case 571:
        BonusOrbs(*this, false, true);
        return;
    case 572:
        BonusOrbs(*this, true, false);
        return;
    case 573:
        BonusOrbs(*this, true, true);
        return;
    case 599:
        Skill599(*this);
        return;

    // Spell cards
    case 600:
        Spell600(*this);
        return;
    case 601:
        WaveStream(*this, false);
        return;
    case 651:
        WaveStream(*this, true);
        return;
    case 602:
        CrushingSpell(*this);
        return;
    case 652:
        CrushingSpell(*this);
        return;
    case 603:
        CheckLedge();
        WaveVolley(*this, false);
        return;
    case 653:
        SetSpellBackground(0, 2);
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
        WaveVolley(*this, true);
        return;
    case 604:
        SpellFan(*this, false);
        return;
    case 654:
        SpellFan(*this, true);
        return;
    case 605:
        DelayedSpell(*this, true, false);
        return;
    case 655:
        DelayedSpell(*this, true, true);
        return;
    case 606:
        DelayedSpell(*this, false, false);
        return;
    case 656:
        DelayedSpell(*this, false, true);
        return;
    case 657: {
        SetSpellBackground(0, 2);
        if (sequence == 4) {
            CheckLedge();
        } else if (ShotLanding(*this, 4)) {
            return;
        }
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 3)) {
                Stop();
                CastAtEffect(*this);
            }
            if (EnteredFrame(*this, 4)) {
                speed.x = action_values[0];
                speed.y = action_values[1];
            }
        }
        if (sequence == 1) {
            if (sequence_time <= 20) {
                strike_immunity = 1;
                projectile_immunity = 1;
            }
            if (sequence_time % 3 == 0 && action_data[0] <= 40) {
                if (sequence_time % 6 == 0) {
                    PlayCharacterSound(103);
                }
                float params[4];
                params[0] = Sin(sequence_time * 6.0f) * 20 - 30 + RandomRange(5) - 2;
                params[1] = RandomRange(20) * 0.1f + 8;
                params[2] = 0;
                params[3] = sequence_time * 6;
                RadialShot(*this, params, 1);
                params[0] =
                    Sin(-static_cast<float>(sequence_time) * 6.0f) * 20 - 150 + RandomRange(5) - 2;
                RadialShot(*this, params, 1);
                params[0] = Sin(sequence_time * 6.0f) * 20 + 60 + RandomRange(5) - 2;
                RadialShot(*this, params, 1);
                params[0] =
                    Sin(-static_cast<float>(sequence_time) * 6.0f) * 20 + 120 + RandomRange(5) - 2;
                RadialShot(*this, params, 1);
                if (sequence_time % 30 == 0) {
                    params[0] = RandomRange(360);
                    params[1] = 0;
                    params[2] = 3;
                    params[3] = sequence_time * 6;
                    RadialShot(*this, params, -1);
                }
                ++action_data[0];
            }
            if (sequence_time >= 130) {
                gravity.y = 0.5f;
                NextSequence();
            }
        }
        return;
    }
    case 608:
        CaptureSpell(*this);
        return;
    case 609:
        TwinSpell(*this, false);
        return;
    case 659:
        TwinSpell(*this, true);
        return;
    case 612:
        HealingSpell(*this);
        return;
    case 613:
        Spell613(*this);
        return;
    case 619:
        Spell619(*this);
        return;
    case 695:
        SystemCard(*this, 4);
        return;
    case 696:
        SystemStrike(*this);
        return;
    // Story mode
    case 707:
        CheckLedge();
        if (speed.x > 12.0f) {
            speed.x -= 0.5;
            if (speed.x < 12.0f) {
                speed.x = 12.0f;
            }
        }
        if (Advance()) {
            SetAction(kStoryIdle);
            return;
        }
        if (sequence == 0 && !frame_time && frame == 3) {
            speed.x = 15.0f;
            DashBurst(*this, 80, 80);
        }
        if (sequence == 1) {
            DashDust(*this, false);
            if (sequence_time > 30) {
                NextSequence();
                return;
            }
        }
        if (sequence == 2) {
            BrakeForward(*this, 0.5f);
        }
        return;
    case 708:
        if (sequence == 0 || sequence == 2) {
            CheckLedge();
        }
        if (sequence == 2) {
            speed.x += 2.0;
            if (speed.x > 0) {
                speed.x = 0;
            }
        }
        if (!IsGrounded()) {
            DashDust(*this, true);
            speed.y -= 0.5;
            if (position.y + speed.y <= GroundHeight()) {
                if (speed.y < 0) {
                    speed.y = 0;
                    position.y = GroundHeight();
                    SetSequence(2);
                    return;
                }
            }
        }
        if (Advance()) {
            SetAction(kStoryIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = -14.0f;
            speed.y = 4.0f;
            BackDashBurst(*this, 80);
        }
        return;
    case 710:
        StoryColumns(*this, false);
        return;
    case 711:
        StoryColumns(*this, true);
        return;
    case 720: {
        if (sequence <= 2 || sequence == 8) {
            CheckLedge();
        }
        if (sequence == 4 || sequence == 5) {
            speed.x *= 0.98f;
            speed.y *= 0.98f;
        }
        if ((sequence == 6 && frame >= 3) || sequence == 7) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(8);
                return;
            }
        }
        if (sequence == 1 && ChargeStoryAttack(*this)) {
            return;
        }
        if (sequence == 3) {
            if (sequence_time % 8 == 0) {
                PlayCharacterSound(31);
            }
            if (sequence_time >= action_data[0]) {
                TurnKeepingSpeed();
                NextSequence();
                return;
            }
            Bounce(*this);
        }
        if (sequence == 5 && ChargeStoryAttack(*this)) {
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            switch (g_Difficulty) {
            case 3:
                action_data[0] = 60;
                break;
            case 2:
                action_data[0] = 60;
                break;
            case 1:
                action_data[0] = 60;
                break;
            case 0:
                action_data[0] = 60;
                break;
            }
        }
        if (EnteredSequence(*this, 3)) {
            action_values[2] = RandomRange(20) * 0.1f * 0.1f;
            action_values[3] = RandomRange(10) * 0.01f + 0.02f;
            switch (g_Difficulty) {
            case 3:
                action_data[0] = 240;
                break;
            case 2:
                action_data[0] = 240;
                break;
            case 1:
                action_data[0] = 240;
                break;
            case 0:
                action_data[0] = 240;
                break;
            }
            float params[3] = {0, 0, 0};
            Spawn(910, position.x + direction * attack_frame->effect_x,
                  position.y - attack_frame->effect_y, direction, -1, params, 3);
        }
        if (EnteredSequence(*this, 5)) {
            switch (g_Difficulty) {
            case 3:
                SetBurstPattern(*this, 5, 10);
                break;
            case 2:
                SetBurstPattern(*this, 4, 8);
                break;
            case 1:
                SetBurstPattern(*this, 3, 6);
                break;
            case 0:
                SetBurstPattern(*this, 3, 2);
                break;
            }
        }
        if (sequence == 6 && EnteredFrame(*this, 2)) {
            TrackOpponent(85, 45);
            PlayCharacterSound(102);
            for (float i = 0; i < action_values[0]; ++i) {
                float params[4];
                params[0] = (i - (action_values[0] - 1) * 0.5f) * 30 + aim_angle;
                params[1] = 7;
                params[2] = 0;
                params[3] = action_values[1];
                Spawn(911, position.x + direction * (Cos(-params[0]) * 80 + attack_frame->effect_x),
                      position.y - attack_frame->effect_y + Sin(-params[0]) * 80, direction, -1, params,
                      4);
            }
            gravity.y = 0.25f;
            speed.x = -3;
            speed.y = 10;
        }
        return;
    }
    case 730:
        StoryOrbit(*this, false);
        return;
    case 731:
        StoryOrbit(*this, true);
        return;
    case 740:
        StoryJumps(*this, false);
        return;
    case 741:
        StoryJumps(*this, true);
        return;
    case 742: {
        AdvanceOrIdle(*this);
        if (sequence != 1 && (sequence != 0 || frame < 3)) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(2);
                return;
            }
        }
        if (!sequence && EnteredFrame(*this, 3)) {
            PlayCharacterSound(40);
            speed.x = 0;
            speed.y = 15;
            gravity.y = 0.3f;
            float params[3];
            params[0] = 0;
            params[1] = 0;
            JumpDebris(*this, params);
            SmallDebris(*this, params);
        }
        return;
    }
    case 750:
        Story750(*this);
        return;
    // On tick 180 the volleys still fire before the sequence change.
    case 751: {
        const float& spread = action_values[0];
        const float& center = aim_angle;
        if (story_countdown <= 0) {
            SetAction(758);
            EndCountdown(*this);
            return;
        }
        if (sequence == 1) {
            if (sequence_time % 2 == 0 && sequence_time <= action_data[1] - 30) {
                GatherParticles(*this);
            }
            if (sequence_time >= action_data[1]) {
                NextSequence();
                TurnKeepingSpeed();
                return;
            }
        }
        if (sequence == 3) {
            if (sequence_time <= 180) {
                action_values[0] *= 0.98f;
                // Sequence 1 sets the interval to 3, 5, 10 or 15.
#ifndef TH123_MATCH_RETAIL_LAYOUT
                if (action_data[2] > 1) {
#endif
                    if (sequence_time % action_data[2] == 0) {
                        PlayCharacterSound(103);
                        float params[4];
                        params[0] = spread + center + RandomRange(10) - 5;
                        params[1] = RandomRange(50) * 0.1f + 10;
                        params[2] = 0.0f;
                        params[3] = sequence_time * 6;
                        FinalShot(*this, params);
                        params[0] = aim_angle - action_values[0] + RandomRange(10) - 5;
                        params[1] = RandomRange(15) * 0.1f + 6;
                        FinalShot(*this, params);
                    }
                    if (sequence_time % action_data[2] == 0 && static_cast<double>(hp) / max_hp <= 0.6f) {
                        PlayCharacterSound(103);
                        float params[4];
                        params[0] = spread + center + RandomRange(10) - 5;
                        params[1] = RandomRange(20) * 0.1f + 2;
                        params[2] = 4.0f;
                        params[3] = sequence_time * 6;
                        FinalShot(*this, params);
                        params[0] = aim_angle - action_values[0] + RandomRange(10) - 5;
                        params[1] = RandomRange(15) * 0.1f + 6;
                        FinalShot(*this, params);
                    }
                    if (sequence_time >= 60 && static_cast<double>(hp) / max_hp <= 0.3f &&
                        sequence_time % (action_data[2] - 1) == 0) {
                        PlayCharacterSound(103);
                        float params[4];
                        params[0] = aim_angle + RandomRange(20) - 10;
                        params[1] = RandomRange(100) * 0.1f + 25;
                        params[2] = 5;
                        params[3] = sequence_time * 6;
                        FinalShot(*this, params);
                    }
#ifndef TH123_MATCH_RETAIL_LAYOUT
                }
#endif
            } else {
                NextSequence();
                return;
            }
            if (sequence_time >= 180) {
                NextSequence();
                return;
            }
        }
        if (Advance()) {
            SetAction(759);
        }
        if (EnteredSequence(*this, 1)) {
            FinalDifficulty(*this, true);
            if (static_cast<double>(hp) / max_hp <= 0.25f) {
                action_data[1] *= 0.5;
            } else if (static_cast<double>(hp) / max_hp <= 0.5f) {
                action_data[1] *= 0.75;
            }
        }
        if (EnteredSequence(*this, 3)) {
            TrackOpponent(180, -180);
        }
        return;
    }
    case 758:
        Story758(*this);
        return;
    case 759:
        Story759(*this);
        return;
    case 770:
        Story770(*this);
        return;
    case 771:
        Story771(*this);
        return;
    case 772:
        Story772(*this);
        return;
    case 773:
        Story773(*this);
        return;
    case 780: {
        switch (sequence) {
        case 1:
            speed.y -= 0.5f;
            if (speed.y < -20) {
                speed.y = -20;
            }
            if (IsLanding()) {
                direction = -1;
                Stop();
                position.y = GroundHeight();
                SetSequence(2);
                opponent->SetAction(788);
                opponent->SetSequence(25);
                PlayCommonSound(3);
                CreateEffect(3, position.x, position.y, direction, 1);
                return;
            }
            break;
        case 3:
            if (frame < 3) {
                StoryBrake(*this);
            } else {
                if (frame <= 8) {
                    speed.x += 0.2f;
                    if (speed.x > 0) {
                        speed.x = 0;
                    }
                } else {
                    speed.x += 0.75f;
                    if (speed.x > 0) {
                        speed.x = 0;
                    }
                }
            }
            break;
        case 4:
            StoryBrake(*this);
            break;
        case 5:
        case 6:
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(7);
                return;
            }
            break;
        case 7:
            BrakeForward(*this, 0.35f);
            break;
        case 9:
        case 10:
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetAction(788);
                SetSequence(4);
                return;
            }
            break;
        case 12:
        case 13:
        case 14:
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.x = 800;
                position.y = GroundHeight();
                SetSequence(15);
                return;
            }
            break;
        }
        if (Advance()) {
            SetAction(Character::kStoryIdle);
            return;
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(Character::kStoryIdle);
        }
        if (sequence == 3 && EnteredFrame(*this, 3)) {
            speed.x = -9;
        }
        if (EnteredSequence(*this, 4)) {
            SetAction(Character::kStoryIdle);
            return;
        }
        if (EnteredSequence(*this, 5)) {
            speed.y = 8.5f;
            float distance = fabs(opponent->position.x - position.x) - 125;
            if (distance < 0) {
                distance = 0;
            }
            gravity.y = 0.5f;
            speed.x = distance / 34;
        }
        if (EnteredSequence(*this, 8)) {
            SetAction(Character::kStoryIdle);
            return;
        }
        if (EnteredSequence(*this, 9)) {
            speed.x = 0;
            gravity.y = 1;
            speed.y = 8;
        }
        if (EnteredSequence(*this, 12)) {
            const float distance = position.x - 800;
            speed.x = distance / 80;
            speed.y = 12;
            gravity.y = 0.3f;
        }
        if (EnteredSequence(*this, 16)) {
            SetAction(Character::kStoryIdle);
            return;
        }
        if (sequence == 16 && EnteredFrame(*this, 3)) {
            speed.x = -2;
        }
        if (EnteredSequence(*this, 17)) {
            SetAction(Character::kStoryIdle);
        }
        return;
    }
    case 788:
        Story788(*this);
        return;
    case 795:
        Story795(*this);
        return;
    case 797:
        EndStoryJump(*this, false);
        return;
    case 798:
        EndStoryJump(*this, true);
        return;
    default:
        UpdateCommonAction();
        return;
    }

    Advance();
}

#pragma inline_depth()
