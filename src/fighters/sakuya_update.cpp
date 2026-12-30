#include "fighters/sakuya.h"

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_start.h"
#include "fighters/action_update.h"
#include "fighters/flight_update.h"
// Keep regular inline <math.h> helpers out-of-line inside __forceinline action helpers.
#pragma inline_depth(0)
#include "fighters/sakuya_shots.h"
#include "fighters/sakuya_skills.h"
#include "fighters/sakuya_spells.h"
#include "fighters/sakuya_story.h"
#include "fighters/spell_update.h"
#include "fighters/story_motion.h"
#include "fighters/story_update.h"

namespace {

using namespace action_update;

// The three clocks can cancel each other during the same update. In
// particular, slowing time checks cancellation before its final tick.
__forceinline void SlowTime(Sakuya& fighter) {
    if (fighter.slow_time > 0) {
        fighter.card_gain_scale = 0;
        if (fighter.opponent->render_mode == kGrayscale && !fighter.grayscale_time) {
            fighter.opponent->render_mode = kNormal;
        }
        if (fighter.freeze_time || fighter.opponent_freeze_time) {
            fighter.slow_time = 0;
        }
        if (fighter.opponent->hp <= 0 || fighter.hp <= 0 || fighter.IsHit()) {
            fighter.slow_time = 0;
        }
        if (fighter.action >= 600 && fighter.action <= 689 &&
            (fighter.action != 601 || fighter.sequence < 4)) {
            fighter.slow_time = 0;
        }
        if (fighter.slow_time % 2 == 0) {
            fighter.pending_time_stop = 1;
        }
        --fighter.slow_time;
    }
}

__forceinline void FreezeTime(Sakuya& fighter) {
    if (fighter.freeze_time > 0) {
        fighter.spirit = fighter.max_spirit;
        fighter.card_gain_scale = 0;
        fighter.strike_immunity = 2;
        fighter.projectile_immunity = 2;
        fighter.pending_time_stop = 2;
        fighter.opponent->render_mode = kGrayscale;
        --fighter.freeze_time;
        if (fighter.slow_time || fighter.opponent_freeze_time) {
            fighter.freeze_time = 0;
        }
        if (fighter.action >= 600 && fighter.action <= 689 &&
            !fighter.sequence && !fighter.frame) {
            fighter.freeze_time = 0;
        }
        if (fighter.opponent->hp <= 0 || fighter.hp <= 0) {
            fighter.freeze_time = 0;
        }
        if (fighter.freeze_time <= 0) {
            fighter.opponent->render_mode = kNormal;
        }
    }
}

__forceinline void FreezeOpponent(Sakuya& fighter) {
    if (fighter.opponent_freeze_time > 0) {
        fighter.opponent->hit_stop = 2;
        fighter.opponent->render_mode = kGrayscale;
        --fighter.opponent_freeze_time;
        if (fighter.slow_time || fighter.freeze_time) {
            fighter.opponent_freeze_time = 0;
        }
        if (fighter.opponent->hp <= 0 || fighter.hp <= 0) {
            fighter.opponent_freeze_time = 0;
        }
        if (fighter.opponent_freeze_time <= 0) {
            fighter.opponent->render_mode = kNormal;
        }
    }
}

__forceinline void RateBonus(Sakuya& fighter) {
    if (fighter.rate_bonus_time > 0) {
        fighter.limit_scale = 0;
        fighter.rate_scale = 0.25f;
        --fighter.rate_bonus_time;
        if (fighter.rate_bonus_time < 0) {
            fighter.rate_bonus_time = 0;
        }
        if (fighter.opponent->hp <= 0 || fighter.hp <= 0) {
            fighter.rate_bonus_time = 0;
        }
    }
}

__forceinline void WakeupHop(Sakuya& fighter, float speed, short turn_frame) {
    if ((fighter.sequence == 0 && fighter.frame <= 3) || fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    if (fighter.sequence < 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(2);
            return;
        }
    }
    if (FinishWakeup(fighter)) {
        return;
    }
    if (fighter.sequence == 2 && fighter.frame == turn_frame && !fighter.frame_time) {
        FaceAfterWakeup(fighter);
    }
    if (!fighter.sequence && fighter.frame == 4 && !fighter.frame_time) {
        fighter.speed.y = 8;
        fighter.speed.x = speed;
        fighter.gravity.y = 0.7f;
    }
}

enum DashMode { kDash, kGuardEscape };
enum DashDirection { kForwards, kBackwards };

__forceinline void ForwardDash(Sakuya& fighter, DashMode mode) {
    fighter.CheckLedge();
    fighter.preserve_speed = true;
    if (mode == kDash && fighter.speed.x > 11) {
        fighter.speed.x -= 0.75f;
        if (fighter.speed.x < 11) {
            fighter.speed.x = 11;
        }
    }
    fighter.Advance();
    if (fighter.sequence == 1) {
        DashDust(fighter, false);
        if (mode == kDash && fighter.input.vertical < 0) {
            if (fighter.input.horizontal * fighter.direction > 0) {
                fighter.SetAction(212);
            } else {
                fighter.SetAction(211);
            }
            return;
        }
        ++fighter.action_data[0];
        if ((fighter.direction * fighter.input.horizontal <= 0 &&
             fighter.action_data[0] > (mode == kGuardEscape ? 13 : 5)) ||
            fighter.action_data[0] > 45) {
            fighter.SetAction(Character::kDashStop);
            return;
        }
    }
    if (fighter.sequence == 0 && fighter.frame == 3 && !fighter.frame_time) {
        fighter.SetHorizontalSpeed(mode == kGuardEscape ? 7.5f : 15.0f);
        DashBurst(fighter, 80, 80);
    }
}

__forceinline void BackDash(Sakuya& fighter) {
    if (fighter.sequence == 0 || fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 3) {
        fighter.speed.x += 2;
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
    }
    if (!fighter.sequence && EnteredFrame(fighter, 2)) {
        fighter.SetHorizontalSpeed(0);
    }
    if (!fighter.IsGrounded()) {
        fighter.speed.x += 10;
        if (fighter.speed.x > -10) {
            fighter.speed.x = -10;
        }
        DashDust(fighter, true);
    }
    if (fighter.sequence < 3) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.speed.y = 0;
            fighter.gravity.y = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(3);
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        fighter.speed.x = 0;
        return;
    }
    if (fighter.sequence == 0 && EnteredFrame(fighter, 2)) {
        fighter.SetHorizontalSpeed(-50);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.y = 4;
        fighter.gravity.y = 0.6f;
        fighter.SetHorizontalSpeed(-30);
        BackDashBurst(fighter, 80);
    }
}

__forceinline void AirDash(Sakuya& fighter, DashDirection travel, DashMode mode) {
    if (EndAirDash(fighter)) {
        return;
    }
    if (travel == kBackwards ? fighter.sequence < 3 :
                               fighter.sequence == 1 || fighter.sequence == 2) {
        DashDust(fighter, travel == kBackwards);
    }
    if (fighter.Advance() && mode == kGuardEscape) {
        fighter.SetAction(Character::kFalling);
    }
    if (travel == kBackwards) {
        if (EnteredSequence(fighter, 1)) {
            fighter.SetHorizontalSpeed(-11);
            fighter.speed.y = 5;
            fighter.gravity.y = 0.6f;
            BackDashBurst(fighter, 120);
        }
    } else if (!fighter.sequence && EnteredFrame(fighter, 2)) {
        fighter.action_data[0] = 0;
        fighter.SetHorizontalSpeed(11);
        fighter.speed.y = 5;
        fighter.gravity.y = 0.6f;
        DashBurst(fighter, 80, 110);
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.TurnKeepingSpeed();
    }
}

__forceinline void AccelerateFlight(Sakuya& fighter) {
    fighter.action_values[0] += 0.3f;
    if (fighter.action_values[0] > 12) {
        fighter.action_values[0] = 12;
    }
}

__forceinline void CutTrail(Sakuya& fighter, float scale, float pose) {
    float trail[3];
    trail[0] = 0;
    trail[1] = scale;
    trail[2] = pose;
    fighter.Spawn(849, fighter.position.x, fighter.position.y, fighter.direction, 1, trail, 3);
}

__forceinline void LightStrike(Sakuya& fighter) {
    if (InterruptGroundAttack(fighter, false)) {
        return;
    }
    if (fighter.preserve_speed) {
        BrakeSlide(fighter, 0.5f);
    }
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 3)) {
        fighter.PlayCommonSound(27);
        fighter.preserve_speed = false;
    }
}

__forceinline void JumpStrike(Sakuya& fighter) {
    if (fighter.CheckAttackTransition(true)) {
        return;
    }
    if (fighter.sequence == 0 || fighter.sequence == 2 || fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 1) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.sequence_time >= 25) {
            fighter.CheckLedge();
        }
    }
    if (fighter.sequence == 3) {
        fighter.speed.y -= fighter.gravity.y;
        fighter.speed.x -= 0.75f;
        if (fighter.speed.x < 3) {
            fighter.speed.x = 3;
        }
        if (fighter.sequence_time >= 24) {
            fighter.speed.x = 5;
            fighter.speed.y = -25;
        }
    }
    if (fighter.sequence < 2) {
        if (fighter.IsLanding()) {
            fighter.PlayCommonSound(29);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(2);
            return;
        }
    } else if (fighter.sequence == 3 && fighter.IsLanding()) {
        fighter.PlayCommonSound(29);
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        fighter.SetSequence(4);
        fighter.PlayCommonSound(22);
        fighter.ShakeCamera(2);
        fighter.CreateEffect(58, fighter.position.x + 135 * fighter.direction, fighter.position.y,
                             fighter.direction, -1);
        return;
    }
    if (!fighter.input.buttons[0]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kIdle);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = 15;
        fighter.speed.y = 4;
        fighter.gravity.y = 0.85f;
    }
}

__forceinline void SweepingTrail(Sakuya& fighter) {
    if (EnteredFrame(fighter, 1)) {
        CutTrail(fighter, 1, 1);
    }
    if (EnteredFrame(fighter, 2)) {
        fighter.PlayCommonSound(29);
    }
    if (EnteredFrame(fighter, 3)) {
        fighter.release_orbit = true;
    }
    if (EnteredFrame(fighter, 4)) {
        fighter.collision = AttackObject::kNoContact;
    }
}

__forceinline void SweepingJump(Sakuya& fighter) {
    if (fighter.sequence == 0 || (fighter.sequence == 2 && fighter.sequence_time >= 30) ||
        fighter.sequence == 3 || fighter.sequence == 4 ||
        (fighter.sequence == 6 && fighter.sequence_time >= 30) || fighter.sequence == 7) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
        fighter.speed.x -= 0.5f;
        if (fighter.speed.x < 5) {
            fighter.speed.x = 5;
        }
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(3);
            return;
        }
    }
    if (fighter.sequence == 5 || fighter.sequence == 6) {
        fighter.speed.y -= fighter.gravity.y;
        fighter.speed.x -= 0.5f;
        if (fighter.speed.x < 7) {
            fighter.speed.x = 7;
        }
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(7);
            return;
        }
    }
    if (!fighter.input.buttons[0]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = 13.5f;
        fighter.speed.y = 12.5f;
        fighter.gravity.y = 1;
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kIdle);
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.speed.x = 15.5f;
        fighter.speed.y = 13.5f;
        fighter.gravity.y = 1;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 4) && fighter.charging) {
        fighter.SetSequence(4);
        fighter.CreateEffect(62, fighter.position.x - 17 * fighter.direction,
                             fighter.position.y + 72, fighter.direction, 1);
        return;
    }
    if (fighter.sequence == 1) {
        SweepingTrail(fighter);
    }
    if (fighter.sequence == 5) {
        SweepingTrail(fighter);
    }
}

__forceinline void ReleasePair(Sakuya& fighter, short frame) {
    if (EnteredFrame(fighter, frame)) {
        fighter.release_orbit = true;
    }
    if (EnteredFrame(fighter, frame + 1)) {
        fighter.release_orbit = true;
    }
}

__forceinline void RenewContact(Sakuya& fighter) {
    if (fighter.collision != AttackObject::kNoContact &&
        ++fighter.action_data[0] > 5) {
        fighter.collision = AttackObject::kNoContact;
        fighter.action_data[0] = 0;
    }
}

} // namespace

void Sakuya::Update() {
    using namespace action_update;
    using namespace sakuya_update;

    center_x = 0;
    center_y = 94;
    GuardEffect(*this, 57, 94, 60, 100);
    SlowTime(*this);
    FreezeTime(*this);
    FreezeOpponent(*this);
    RateBonus(*this);
    if (hit_stop || opponent->time_stop) {
        return;
    }
    // The clock ring (720) and frozen circle (740) share one parameter.
    // It holds the starting angle in 720 and the projectile variant in 740.
    float story_parameter;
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
        SetHorizontalSpeed(6);
        break;
    case kWalkBack:
        CheckLedge();
        SetHorizontalSpeed(-6);
        break;
    case kJump:
        Jump(*this, 0, 15, 0.7f);
        return;
    case kJumpForward:
        Jump(*this, 5, 15, 0.7f);
        return;
    case kJumpBack:
        Jump(*this, -5, 15, 0.7f);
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
        WakeupHop(*this, 12.5f, 1);
        return;
    case 198:
        WakeupHop(*this, -12.5f, 3);
        return;
    case kLastWakeup:
        CheckLedge();
        if (FinishWakeup(*this)) {
            return;
        }
        if (sequence == 0 && frame == 9 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        return;

    // Movement
    case kDashForward:
        ForwardDash(*this, kDash);
        return;
    case kDashBack:
        BackDash(*this);
        return;
    case kAirDashForward:
        AirDash(*this, kForwards, kDash);
        return;
    case kAirDashBack:
        AirDash(*this, kBackwards, kDash);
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
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        HighJump(*this, 0, 20, 0.7f);
        return;
    case kJumpCancelForward:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        HighJump(*this, 10, 15, 0.7f);
        return;
    case kJumpCancelBack:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        HighJump(*this, -10, 15, 0.7f);
        return;
    case 211:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        HighJump(*this, 2.5f, 20, 0.7f);
        return;
    case 212:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        HighJump(*this, 10, 15, 0.7f);
        return;
    case kFlight:
        if (!flight_update::AdvanceFlight(*this)) {
            return;
        }
        flight_update::ReadDirection(*this);
        if (sequence == 5 || sequence == 6) {
            speed.y -= gravity.y;
        }
        if (sequence > 0 && sequence < 5) {
            flight_update::Steer(*this, 0.5f, 1);
            AccelerateFlight(*this);
            if (weather == kFreeGuardEscape) {
                SpendSpirit(5, 1);
            } else {
                SpendSpirit(10, 1);
            }
            flight_update::OrientSprite(*this);
            if (flight_update::CanRecover(*this, 10)) {
                flight_update::BeginRecovery(*this);
                return;
            }
        }
        flight_update::LandFlight(*this);
        return;
    case 215: // Slide to a stop after landing in flight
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
        if (Advance()) {
            SetAction(kIdle);
            return;
        }
        return;
    case action_start::kAlternateFlight: // Flight aimed at the opponent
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
            flight_update::Steer(*this, 0.25f, 0.75f);
            AccelerateFlight(*this);
            if (weather == kFreeGuardEscape) {
                SpendSpirit(10, 1);
            } else {
                SpendSpirit(15, 60);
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
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        HighJump(*this, 0, 20, 0.7f);
        return;
    case 221:
        HighJumpOrLand(*this, 10, 15, 0.7f);
        return;
    case kEscapeDownBack:
        HighJumpOrLand(*this, -10, 15, 0.7f);
        return;
    case kEscapeForward:
        ForwardDash(*this, kGuardEscape);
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
        if (!sequence && EnteredFrame(*this, 2)) {
            speed.x = 0;
        }
        if (!IsGrounded()) {
            speed.x += 10;
            if (speed.x > -10) {
                speed.x = -10;
            }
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
            return;
        }
        if (sequence == 0 && EnteredFrame(*this, 2)) {
            SetHorizontalSpeed(-50);
        }
        if (EnteredSequence(*this, 1)) {
            speed.y = 4;
            gravity.y = 0.6f;
            SetHorizontalSpeed(-30);
            BackDashBurst(*this, 80);
        }
        return;
    case kEscapeAirBack:
        AirDash(*this, kBackwards, kGuardEscape);
        return;
    case kEscapeAirForward:
        AirDash(*this, kForwards, kGuardEscape);
        return;

    // Normal attacks
    case 300:
    case 330:
        LightStrike(*this);
        return;
    case 302:
        JumpStrike(*this);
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
        if (EnteredFrame(*this, 4)) {
            PlayCommonSound(28);
        }
        return;
    case 304:
        SweepingJump(*this);
        return;
    case 305:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame > 4) {
            BrakeForward(*this, 1);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(28);
        }
        return;
    case 306:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(28);
        }
        return;
    case 307:
        if (sequence == 0) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                NextSequence();
                position.y = GroundHeight();
                Stop();
                return;
            }
        } else {
            CheckLedge();
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 2)) {
                PlayCommonSound(29);
            }
            ReleasePair(*this, 4);
        }
        return;
    case 308:
        if (!input.buttons[0]) {
            charging = 0;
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
            if (EnteredFrame(*this, 6)) {
                PlayCommonSound(28);
                CutTrail(*this, 0, 0);
            }
            ReleasePair(*this, 8);
            if (EnteredFrame(*this, 9)) {
                gravity.y = 0.6f;
            }
        }
        return;
    case 309:
        if (!input.buttons[0]) {
            charging = 0;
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
            if (EnteredFrame(*this, 2)) {
                gravity.y = 0.8f;
                speed.y = 12;
            }
            if (EnteredFrame(*this, 4)) {
                CutTrail(*this, 0, 1);
            }
            if (EnteredFrame(*this, 5)) {
                PlayCommonSound(29);
            }
            ReleasePair(*this, 5);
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
            // The rolling sequence counts contact twice per tick.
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
        if (Advance()) {
            SetAction(kFalling);
        }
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
    case 301:
    case 321:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (preserve_speed) {
            BrakeSlide(*this, 0.5f);
        }
        if (frame >= 4) {
            BrakeForward(*this, 1.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            speed.x = 20;
            preserve_speed = false;
        }
        if (EnteredFrame(*this, 4)) {
            speed.x = 5;
            PlayCommonSound(28);
        }
        return;
    case 322:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        BrakeForward(*this, 0.5f);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(29);
            preserve_speed = false;
        }
        ReleasePair(*this, 3);
        return;

    // Light projectiles
    case 400:
        FanShot(*this, kGroundShot, kLevelFan, -20, 20);
        return;
    case 401:
        FanShot(*this, kGroundShot, kHighFan, -40, -20);
        return;
    case 402:
        FanShot(*this, kGroundShot, kCrouchFan, 0, 0);
        return;
    case 404:
        if (sequence == 2) {
            CheckLedge();
        }
        if (!input.buttons[1]) {
            charging = 0;
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            RecoverShot(*this, 2);
            return;
        }
        FanShot(*this, kAirShot, kLevelFan, -20, 20);
        return;
    case 405:
        if (sequence == 2) {
            CheckLedge();
        }
        if (!input.buttons[1]) {
            charging = 0;
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            RecoverShot(*this, 2);
            return;
        }
        FanShot(*this, kAirShot, kHighFan, -10, 10);
        return;
    case 406:
        if (sequence == 2) {
            CheckLedge();
        }
        if (!input.buttons[1]) {
            charging = 0;
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            RecoverShot(*this, 2);
            return;
        }
        FanShot(*this, kAirShot, kLowFan, 40, 60);
        return;
    case 408:
        CheckLedge();
        if (frame >= 4) {
            speed.x -= 0.5f;
        }
        if (speed.x < 0) {
            speed.x = 0;
        }
        if (collision != kNoContact) {
            action_data[0] = 1;
        }
        AdvanceOrIdle(*this);
        if (sequence == 0) {
            if (EnteredFrame(*this, 2)) {
                PlayCommonSound(29);
            }
            if (EnteredFrame(*this, 4)) {
                collision = kNoContact;
                release_orbit = true;
            }
            if (EnteredFrame(*this, 5)) {
                collision = kNoContact;
                release_orbit = true;
            }
            if (EnteredFrame(*this, 6) && action_data[0] == 1) {
                collision = kHitContact;
            }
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

    // Heavy projectiles
    case 410:
        HeavyShot(*this, kGroundShot, kSweep);
        return;
    case 411:
        HeavyShot(*this, kGroundShot, kColumn);
        return;
    case 412:
        LowHeavyShot(*this);
        return;
    case 414:
        if (sequence == 2) {
            CheckLedge();
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            RecoverShot(*this, 2);
            return;
        }
        if (!input.buttons[2]) {
            charging = 0;
        }
        Sweep(*this, kAirShot);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        HeavyShot(*this, kAirShot, kSweep);
        return;
    case 415:
        if (sequence == 2) {
            CheckLedge();
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            RecoverShot(*this, 2);
            return;
        }
        if (!input.buttons[2]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        HeavyShot(*this, kAirShot, kColumn);
        return;
    case 416:
        if (sequence == 2) {
            CheckLedge();
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            RecoverShot(*this, 2);
            return;
        }
        if (!input.buttons[2]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        HeavyShot(*this, kAirShot, kDescending);
        return;
    case 418:
        CheckLedge();
        if (frame <= 4) {
            speed.x -= 0.5f;
        }
        if (frame >= 7) {
            speed.x -= 0.75f;
        }
        if (speed.x < 0) {
            speed.x = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            PlayCommonSound(29);
            speed.x = 20;
            preserve_speed = false;
        }
        ReleasePair(*this, 4);
        return;

    // First skill command
    case 500:
        GroundRing(*this, kSkillB);
        return;
    case 501:
        GroundRing(*this, kSkillC);
        return;
    case 502:
        if (sequence == 5) {
            CheckLedge();
        }
        skill_index = 0;
        SustainRing(*this, kAirShot, 25);
        if (sequence == 3 || sequence == 4) {
            collision = kHitContact;
            speed.y -= gravity.y;
            if (IsLanding()) {
                LandRing(*this);
                return;
            }
            if (sequence == 4 && sequence_time >= 20) {
                SetAction(kFalling);
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            LaunchAirRing(*this);
        }
        if (sequence == 5) {
            if (frame == 0) {
                if (frame_time == 7 && skill_levels[0] >= 1) {
                    NextFrame();
                    return;
                }
                if (frame_time == 6 && skill_levels[0] >= 3) {
                    NextFrame();
                    return;
                }
            }
            if (frame == 1) {
                if (frame_time == 8 && skill_levels[0] >= 1) {
                    SetAction(kIdle);
                    return;
                }
                if (frame_time == 7 && skill_levels[0] >= 3) {
                    SetAction(kIdle);
                }
            }
        }
        return;
    case 503:
        if (sequence == 5) {
            CheckLedge();
        }
        skill_index = 0;
        SustainRing(*this, kAirShot, 45);
        if (sequence == 3 || sequence == 4) {
            collision = kHitContact;
            speed.y -= gravity.y;
            if (IsLanding()) {
                LandRing(*this);
                return;
            }
            if (sequence == 4 && sequence_time >= 30) {
                SetAction(kFalling);
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            LaunchAirRing(*this);
        }
        if (sequence == 5) {
            if (frame == 0) {
                if (frame_time == 7 && skill_levels[0] >= 1) {
                    NextFrame();
                    return;
                }
                if (frame_time == 6 && skill_levels[0] >= 3) {
                    NextFrame();
                    return;
                }
            }
            if (frame == 1) {
                if (frame_time == 8 && skill_levels[0] >= 1) {
                    SetAction(kIdle);
                    return;
                }
                if (frame_time == 7 && skill_levels[0] >= 3) {
                    SetAction(kIdle);
                }
            }
        }
        return;
    case 505:
        ClockFace(*this, kSkillB);
        return;
    case 506:
        ClockFace(*this, kSkillC);
        return;
    case 510:
        Orbit(*this);
        return;
    case 511:
        CheckLedge();
        skill_index = 8;
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            collision = kHitContact;
            SkillFlash(*this);
            PayForSkill(*this);
        }
        return;

    // Second skill command
    case 520:
        KnifeSkill(*this, kSkillB, kSpread);
        return;
    case 521:
        KnifeSkill(*this, kSkillC, kSpread);
        return;
    case 525:
        KnifeSkill(*this, kSkillB, kReturn);
        return;
    case 526:
        KnifeSkill(*this, kSkillC, kReturn);
        return;
    case 530:
        KnifeSkill(*this, kSkillB, kUpward);
        return;
    case 531:
        KnifeSkill(*this, kSkillC, kUpward);
        return;

    // Third skill command
    case 540:
        KnifeVolley(*this, kGroundShot, kSkillB, kStraight);
        return;
    case 541:
        KnifeVolley(*this, kGroundShot, kSkillC, kStraight);
        return;
    case 542:
        if (sequence == 1) {
            CheckLedge();
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 1) {
            RecoverShot(*this, 1);
            return;
        }
        KnifeVolley(*this, kAirShot, kSkillB, kStraight);
        return;
    case 543:
        if (sequence == 1) {
            CheckLedge();
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 1) {
            RecoverShot(*this, 1);
            return;
        }
        KnifeVolley(*this, kAirShot, kSkillC, kStraight);
        return;
    case 545:
        KnifeWall(*this, kGroundShot, kSkillB);
        return;
    case 546:
        KnifeWall(*this, kGroundShot, kSkillC);
        return;
    case 547:
        KnifeWall(*this, kAirShot, kSkillB);
        return;
    case 548:
        if (sequence == 4) {
            CheckLedge();
        }
        skill_index = 6;
        if (!input.buttons[1]) {
            charging = 0;
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 4) {
            air_moves = 0;
            Stop();
            position.y = GroundHeight();
            SetSequence(4);
            return;
        }
        AdvanceOrIdle(*this);
        if (!sequence && frame == 1 && skill_levels[6] >= 2 && frame_time >= 2) {
            NextFrame();
            return;
        }
        if (EnteredSequence(*this, 4)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = -10;
            speed.y = 5;
            gravity.y = 0.5f;
            GainCardGauge(50);
            if (skill_levels[6] >= 3) {
                SpendSpirit(200, 60);
            } else {
                SpendSpirit(200, 120);
            }
            collision = kHitContact;
            float shot[3];
            shot[0] = 0;
            shot[1] = 15;
            shot[2] = 0;
            switch (skill_levels[6]) {
            case 1:
                KnifeRow(*this, shot, 4, 150, 40, 45, 22.5f, true);
                KnifeRow(*this, shot, 3, 120, 60, 60, 30, true);
                break;
            case 2:
                KnifeRow(*this, shot, 5, 150, 20, 45, 0, true);
                KnifeRow(*this, shot, 4, 120, 40, 60, 0, true);
                break;
            case 3:
                KnifeRow(*this, shot, 6, 150, 0, 36, 0, true);
                KnifeRow(*this, shot, 5, 120, 20, 45, 0, true);
                break;
            case 4:
                KnifeRow(*this, shot, 7, 150, -20, 30, 0, true);
                KnifeRow(*this, shot, 6, 120, 0, 36, 0, true);
                break;
            }
            PlayCharacterSound(15);
        }
        return;
    case 550:
        KnifeVolley(*this, kGroundShot, kSkillB, kCurved);
        return;
    case 551:
        CheckLedge();
        skill_index = 10;
        if (!input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 7)) {
                GainCardGauge(50);
                SpendSpirit(200, 120);
                collision = kHitContact;
                CurvedKnives(*this, kGroundShot, kSkillC);
                PlayCharacterSound(12);
            }
        }
        if (sequence == 1 && !frame && !charging) {
            SetSequence(0);
            frame = 7;
        }
        return;
    case 552:
        if (sequence == 1) {
            CheckLedge();
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 1) {
            RecoverShot(*this, 1);
            return;
        }
        KnifeVolley(*this, kAirShot, kSkillB, kCurved);
        return;
    case 553:
        if (sequence == 1) {
            CheckLedge();
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 1) {
            RecoverShot(*this, 1);
            return;
        }
        if (!input.buttons[2]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 5)) {
                GainCardGauge(50);
                SpendSpirit(200, 120);
                collision = kHitContact;
                CurvedKnives(*this, kAirShot, kSkillC);
                PlayCharacterSound(12);
            }
            if (EnteredFrame(*this, 7)) {
                gravity.y = 0.5f;
            }
        }
        return;

    // Fourth skill command
    case 560:
        Vanish(*this, kGroundShot);
        return;
    case 561:
        if (!sequence || sequence == 4) {
            CheckLedge();
        }
        skill_index = 3;
        if (EnteredSequence(*this, 2)) {
            speed.x = 0;
            speed.y = 0;
        }
        if (sequence == 1 && sequence_time >= 10) {
            VanishTrail(*this, kGroundShot);
            NextSequence();
            speed.x = -450;
            speed.y = 30;
            if (skill_levels[3] >= 4) {
                speed.y = 15;
            }
            gravity.y = 0.25f;
            PlayCharacterSound(13);
            return;
        }
        if (sequence == 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                NextSequence();
                Stop();
                position.y = GroundHeight();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 3)) {
            Reappear(*this);
        }
        if (EnteredSequence(*this, 1)) {
            GainCardGauge(50);
            SpendSpirit(200, 120);
            for (float i = 0; i < 6; i += 1.0f) {
                float trail[3];
                trail[0] = 0;
                trail[1] = 0;
                trail[2] = i;
                Spawn(813, position.x - 8 * direction, position.y + 115, direction, 1, trail, 3);
            }
        }
        if (sequence >= 3 && skill_levels[3] >= 4) {
            strike_immunity = 2;
        }
        return;
    case 562:
        Vanish(*this, kAirShot);
        return;
    case 563:
        skill_index = 3;
        if (EnteredSequence(*this, 2)) {
            speed.x = 0;
            speed.y = 0;
        }
        if (sequence == 1 && sequence_time >= 10) {
            VanishTrail(*this, kAirShot);
            NextSequence();
            speed.x = -350;
            speed.y = 30;
            if (skill_levels[3] >= 4) {
                speed.y = 15;
            }
            gravity.y = 0.5f;
            PlayCharacterSound(13);
            return;
        }
        if (sequence == 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                NextSequence();
                Stop();
                position.y = GroundHeight();
                return;
            }
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 3)) {
            Reappear(*this);
        }
        if (EnteredSequence(*this, 1)) {
            GainCardGauge(50);
            SpendSpirit(200, 120);
            for (float i = 0; i < 6; i += 1.0f) {
                float trail[3];
                trail[0] = 0;
                trail[1] = 0;
                trail[2] = i;
                Spawn(813, position.x - 8 * direction, position.y + 115, direction, 1, trail, 3);
            }
        }
        if (EnteredSequence(*this, 4)) {
            TurnKeepingSpeed();
        }
        if (sequence >= 3 && skill_levels[3] >= 4) {
            strike_immunity = 2;
        }
        return;
    // The two ground counters have separate action entries.
    case 565:
        GroundCounter(*this);
        return;
    case 566:
        GroundCounter(*this);
        return;
    // On landing, the B counter returns to idle and C resumes falling.
    case 567: {
        if (sequence >= 2) {
            CheckLedge();
        }
        skill_index = 7;
        if (!sequence) {
            if (collision == kParried) {
                FlashCounter(*this);
            }
            if (frame >= 9) {
                speed.y -= gravity.y;
                if (IsLanding()) {
                    Stop();
                    position.y = GroundHeight();
                    SetSequence(3);
                    return;
                }
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            ReleaseCounter(*this);
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 1) && skill_levels[7] >= 3) {
                NextFrame();
                return;
            }
            if (EnteredFrame(*this, 4)) {
                GainCardGauge(50);
                SpendSpirit(200, 120);
            }
            if (EnteredFrame(*this, 9)) {
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 568: {
        if (sequence >= 2) {
            CheckLedge();
        }
        skill_index = 7;
        if (!sequence) {
            if (collision == kParried) {
                FlashCounter(*this);
            }
            if (frame >= 11) {
                speed.y -= gravity.y;
                if (IsLanding()) {
                    Stop();
                    position.y = GroundHeight();
                    SetSequence(3);
                    return;
                }
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            ReleaseCounter(*this);
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 1) && skill_levels[7] >= 3) {
                NextFrame();
                return;
            }
            if (EnteredFrame(*this, 4)) {
                GainCardGauge(50);
                SpendSpirit(200, 120);
            }
            if (EnteredFrame(*this, 11)) {
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 570:
        CheckLedge();
        skill_index = 11;
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 2)) {
                DashClock(*this, 0);
            }
            if (EnteredFrame(*this, 4)) {
                DashFlash(*this);
                speed.x = 17.5f;
            }
        }
        if (sequence == 1) {
            if (sequence_time >= 15) {
                NextSequence();
                return;
            }
            if (position.x > opponent->position.x && direction == -1 &&
                position.x - opponent->position.x <= 200) {
                NextSequence();
                return;
            }
            if (position.x < opponent->position.x && direction == 1 &&
                opponent->position.x - position.x <= 200) {
                NextSequence();
                return;
            }
        }
        if (sequence == 2) {
            if (frame >= 0) {
                speed.x -= 0.5f;
                if (speed.x < 0) {
                    speed.x = 0;
                }
            }
            if (collision != kNoContact) {
                action_data[0] = 1;
            }
            if (EnteredFrame(*this, 4)) {
                PlayCharacterSound(55);
            }
            if (frame == 7) {
                if (frame_time >= 32 && skill_levels[11] >= 2) {
                    NextFrame();
                    return;
                }
                if (frame_time >= 29 && skill_levels[11] >= 4) {
                    NextFrame();
                }
            }
        }
        return;
    case 571:
        CheckLedge();
        skill_index = 11;
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            DashClock(*this, 6);
            DashFlash(*this);
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 2 && EnteredFrame(*this, 2)) {
            speed.x = 17.5f;
            DashFlash(*this);
        }
        if (sequence == 3) {
            if (sequence_time >= 15) {
                NextSequence();
                return;
            }
            if (position.x > opponent->position.x && direction == -1 &&
                position.x - opponent->position.x <= 200) {
                NextSequence();
                return;
            }
            if (position.x < opponent->position.x && direction == 1 &&
                opponent->position.x - position.x <= 200) {
                NextSequence();
                return;
            }
        }
        if (sequence == 4) {
            if (frame >= 0) {
                speed.x -= 0.5f;
                if (speed.x < 0) {
                    speed.x = 0;
                }
            }
            if (EnteredFrame(*this, 4)) {
                PlayCharacterSound(55);
            }
            if (frame == 7) {
                if (frame_time >= 8 && skill_levels[11] >= 2) {
                    NextFrame();
                    return;
                }
                if (frame_time >= 7 && skill_levels[11] >= 4) {
                    NextFrame();
                }
            }
        }
        return;
    case 599:
        if (action_data[0] > 0 && frame < 7 && action_data[0] < 12) {
            action_data[2] = static_cast<short>(RandomU32() % 35);
            float shot[3];
            shot[0] = static_cast<float>(-20 - action_data[2]);
            shot[1] = static_cast<float>(static_cast<short>(RandomU32() % 5 + 10));
            shot[2] = 0;
            Spawn(807, position.x + (action_data[0] + 1) * direction * 20, position.y, direction, 1,
                  shot, 3);
            shot[0] = static_cast<float>(RandomU32() % 360);
            shot[1] = 0;
            shot[2] = 1;
            Spawn(801, position.x + (action_data[0] + 1) * direction * 20, position.y, direction, 1,
                  shot, 3);
            if (action_data[0] == 1) {
                PlayCharacterSound(0);
                SpendSpirit(200, 120);
            }
            ++action_data[0];
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 5)) {
            action_data[0] = 1;
        }
        return;

    // Spell cards
    case 600:
        GroundSpell(*this);
        if (sequence == 1) {
            if (sequence_time >= 32) {
                NextSequence();
                return;
            }
            if (sequence_time % 2 == 0 && sequence_time <= 30) {
                float shot[4];
                shot[0] = sequence_time * 12 + 90.0f;
                shot[1] = 15;
                shot[2] = 0;
                shot[3] = 90;
                RevolvingKnife(*this, 850, shot, 4, 100);
                shot[0] = sequence_time * 12 + 270.0f;
                RevolvingKnife(*this, 850, shot, 4, 100);
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            PlayCharacterSound(50);
        }
        if (!sequence && EnteredFrame(*this, 3)) {
            StopForSpell(*this, -23, 158);
        }
        return;
    case 601:
        GroundSpell(*this);
        if (sequence == 4 && sequence_time >= 45) {
            NextSequence();
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 2)) {
            StopForSpell(*this, 26, 88);
        }
        if (EnteredSequence(*this, 4)) {
            ClockSpell(*this, 851, 52);
            slow_time = 300;
        }
        return;
    case 602:
        if (!sequence || sequence == 4) {
            CheckLedge();
        }
        SetSpellBackground(5, 2);
        if (sequence == 1) {
            if (sequence_time % 4 == 0) {
                StreamWave(*this, kDoubleStream);
            }
            if (sequence_time > 90) {
                NextSequence();
                return;
            }
        }
        if (sequence == 2 || sequence == 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                SetSequence(4);
                Stop();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 4)) {
            StopForSpell(*this, 30, 85);
        }
        if (EnteredSequence(*this, 1)) {
            strike_immunity = 12;
            speed.x = 0.5f;
            speed.y = 1.0f;
            gravity.y = 0.5f;
        }
        return;
    case 603:
        Dial(*this, kGroundShot);
        return;
    case 653:
        Dial(*this, kAirShot);
        return;
    case 604:
        GroundSpell(*this);
        if (sequence == 1 && sequence_time >= 60) {
            NextSequence();
            StopForSpell(*this, 26, 88);
        }
        if (sequence == 4 && sequence_time >= 45) {
            NextSequence();
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 4)) {
            ClockSpell(*this, 854, 53);
            SetTimeStop(40);
            freeze_time = 300;
            rate_bonus_time = 300;
        }
        return;
    case 605:
        if (!sequence || sequence == 4) {
            CheckLedge();
        }
        SetSpellBackground(5, 2);
        if (sequence == 1) {
            if (sequence_time % 4 == 0) {
                StreamWave(*this, kTripleStream);
            }
            if (sequence_time > 90) {
                NextSequence();
                return;
            }
        }
        if (sequence == 2 || sequence == 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                SetSequence(4);
                Stop();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 4)) {
            StopForSpell(*this, 30, 85);
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = 0.5f;
            speed.y = 0.9f;
            gravity.y = 0.5f;
        }
        return;
    case 606:
        GroundClockBurst(*this);
        return;
    case 607:
        RandomStream(*this);
        return;
    case 608:
        ForwardClock(*this, true);
        return;
    case 609:
        SlowDial(*this);
        return;
    case 610:
        ForwardClock(*this, false);
        return;
    case 611:
        GroundSpell(*this);
        if (sequence == 4) {
            if (sequence_time % 2 == 0 && action_values[0] < 7) {
                float shot[4];
                shot[0] = action_values[0] * 25 - 80;
                shot[1] = 10;
                shot[2] = 3;
                shot[3] = 2;
                TimeKnife(*this, shot);
                shot[0] = 80 - action_values[0] * 25;
                shot[3] = -2;
                TimeKnife(*this, shot);
                action_values[0] += 1.0f;
            }
            if (sequence_time >= 60) {
                NextSequence();
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 2)) {
            StopForSpell(*this, 26, 88);
        }
        if (EnteredSequence(*this, 4)) {
            ClockSpell(*this, 854, 53);
            SetTimeStop(60);
            freeze_time = 60;
        }
        return;
    case 612:
        GroundSpell(*this);
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                SetTimeStop(40);
                freeze_time = 0;
                slow_time = 0;
                PlayCommonSound(23);
                CreateEffect(115, position.x + direction * attack_frame->effect_x,
                             position.y - attack_frame->effect_y, direction, 1);
                SpendSpellCard(*this);
            }
            if (EnteredFrame(*this, 12)) {
                float shot[3];
                shot[0] = 0;
                shot[1] = 40;
                shot[2] = 7;
                Spawn(862, position.x + direction * attack_frame->effect_x,
                      position.y - attack_frame->effect_y, direction, 1, shot, 3);
                PlayCharacterSound(15);
            }
        }
        return;
    case 656:
        SetSpellBackground(5, 2);
        if (sequence == 1 && sequence_time > 36) {
            NextSequence();
            return;
        }
        if (sequence < 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(3);
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 3)) {
                StopForSpell(*this, -23, 158);
            }
            if (EnteredFrame(*this, 8)) {
                PlayCharacterSound(15);
                for (float i = 0; i < 30; i += 1.0f) {
                    float shot[4];
                    shot[0] = i * 12;
                    shot[1] = 6;
                    shot[2] = 0;
                    RevolvingKnife(*this, 856, shot, 3, 100);
                }
            }
        }
        if (sequence == 2 && EnteredFrame(*this, 1)) {
            gravity.y = 0.5f;
        }
        return;
    case 695:
        SystemCard(*this, 8);
        return;
    case 696:
        CheckLedge();
        BrakeForward(*this, 0.5f);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(29);
            preserve_speed = false;
        }
        return;

    // Story mode
    case 707:
        story::Dash(*this, false);
        return;
    case 708:
        if (sequence == 2) {
            CheckLedge();
            speed.x += 2;
            if (speed.x > 0) {
                speed.x = 0;
            }
        }
        if (!IsGrounded()) {
            DashDust(*this, true);
        }
        if (sequence < 2) {
            speed.y -= 0.5f;
            if (IsLanding()) {
                speed.y = 0;
                gravity.y = 0;
                position.y = GroundHeight();
                SetSequence(2);
                return;
            }
        }
        if (Advance()) {
            SetAction(kStoryIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = -14;
            speed.y = 4;
            BackDashBurst(*this, 80);
        }
        return;
    case 710:
        CheckLedge();
        if (sequence == 1 && sequence_time > 90) {
            NextSequence();
            return;
        }
        story::AdvanceStory(*this);
        if (!sequence && EnteredFrame(*this, 7)) {
            StoryBurst(*this);
        }
        return;
    case 711:
        StoryJump(*this);
        return;
    case 720:
        CheckLedge();
        if (sequence == 1 && sequence_time >= 40) {
            NextSequence();
        }
        if (sequence == 3 && sequence_time >= 45) {
            NextSequence();
        }
        story::AdvanceStory(*this);
        if (EnteredSequence(*this, 3)) {
            PlayCharacterSound(53);
            float shot[3];
            shot[0] = static_cast<float>(RandomRange(360));
            shot[1] = 15;
            shot[2] = 4;
            Spawn(901, position.x, position.y + 130, direction, 1, shot, 3);
            shot[1] = 15;
            shot[2] = 5;
            Spawn(901, position.x, position.y + 130, direction, 1, shot, 3);
            shot[1] = -15;
            shot[2] = 6;
            Spawn(901, position.x, position.y + 130, direction, 1, shot, 3);
            switch (g_Difficulty) {
            case 3: StoryClockRing(*this, shot, story_parameter, 8, 45); break;
            case 2: StoryClockRing(*this, shot, story_parameter, 6, 60); break;
            case 1: StoryClockRing(*this, shot, story_parameter, 5, 72); break;
            case 0: StoryClockRing(*this, shot, story_parameter, 4, 90); break;
            }
        }
        return;
    case 721:
        if (sequence == 4 && sequence_time > 60) {
            NextSequence();
            return;
        }
        if (sequence > 0) {
            speed.y -= gravity.y;
            if (sequence < 5 && speed.y < 0) {
                speed.y = 0;
                speed.x = 0;
            }
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetAction(709);
                return;
            }
        }
        if (action_data[0] == 1 && sequence_time % 4 == 0) {
            float shot[3];
            switch (g_Difficulty) {
            case 3: StoryFan(*this, shot, 10); break;
            case 2: StoryFan(*this, shot, 8); break;
            case 1: StoryFan(*this, shot, 6); break;
            case 0: StoryFan(*this, shot, 4); break;
            }
        }
        if (Advance()) {
            SetAction(704);
            gravity.y = 0.25f;
            return;
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = story_jump_speed.x;
            speed.y = story_jump_speed.y;
            gravity.y = story_jump_gravity;
        }
        if (sequence == 3 && EnteredFrame(*this, 7)) {
            gravity.y = 0;
            PlayCharacterSound(1);
            action_data[0] = 1;
        }
        if (sequence == 5 && EnteredFrame(*this, 1)) {
            gravity.y = 0.25f;
        }
        return;
    case 722:
        if (!sequence || sequence == 4) {
            CheckLedge();
        }
        if (EnteredSequence(*this, 2)) {
            speed.x = 0;
            speed.y = 0;
        }
        if (sequence == 1 && sequence_time >= 10) {
            VanishTrail(*this, kGroundShot);
            NextSequence();
            if (direction == 1) {
                if (position.x > 640) {
                    speed.x = -250.0f - RandomRange(450);
                } else {
                    speed.x = RandomRange(450) + 250.0f;
                }
            } else {
                if (position.x > 640) {
                    speed.x = RandomRange(450) + 250.0f;
                } else {
                    speed.x = -250.0f - RandomRange(450);
                }
            }
            speed.y = 30;
            gravity.y = 0.25f;
            PlayCharacterSound(13);
            return;
        }
        if (sequence == 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                NextSequence();
                Stop();
                position.y = GroundHeight();
                return;
            }
        }
        story::AdvanceStory(*this);
        if (EnteredSequence(*this, 3)) {
            Reappear(*this);
        }
        if (EnteredSequence(*this, 1)) {
            for (float i = 0; i < 6; i += 1.0f) {
                float trail[3];
                trail[0] = 0;
                trail[1] = 0;
                trail[2] = i;
                Spawn(813, position.x - 8 * direction, position.y + 115, direction, 1, trail, 3);
            }
        }
        return;
    case 730:
        CheckLedge();
        if (sequence == 1) {
            if (sequence_time == 40) {
                StoryFreeze(*this);
            }
            if (sequence_time >= 100) {
                NextSequence();
                return;
            }
        }
        if (sequence == 4 && sequence_time >= 75) {
            NextSequence();
        }
        story::AdvanceStory(*this);
        if (EnteredSequence(*this, 3)) {
            float shot[3];
            shot[0] = 0;
            switch (g_Difficulty) {
            case 3:
                shot[2] = 0;
                StoryColumn(*this, shot, 8, 100, -20);
                StoryColumn(*this, shot, 7, 50, -5);
                break;
            case 2:
                shot[2] = 1;
                StoryColumn(*this, shot, 8, 100, -20);
                StoryColumn(*this, shot, 7, 50, -5);
                break;
            case 1:
                shot[2] = 1;
                StoryColumn(*this, shot, 6, 100, 10);
                StoryColumn(*this, shot, 5, 50, 25);
                break;
            case 0:
                shot[2] = 1;
                StoryColumn(*this, shot, 6, 100, 10);
                StoryColumn(*this, shot, 5, 50, 25);
                break;
            }
            PlayCharacterSound(55);
        }
        return;
    case 740: {
        // Invalid difficulties do not initialize either field in the original.
        CheckLedge();
        if (sequence == 1) {
            int wait;
#ifndef TH123_MATCH_RETAIL_LAYOUT
            wait = 70;
#endif
            switch (g_Difficulty) {
            case 3:
                wait = 60;
                break;
            case 2:
                wait = 70;
                break;
            case 1:
                wait = 70;
                break;
            case 0:
                wait = 70;
                break;
            }
            if (sequence_time >= wait) {
                NextSequence();
                StoryFreeze(*this);
                return;
            }
        }
        if (sequence == 3) {
            if (sequence_time >= 60) {
                NextSequence();
            }
            if (sequence_time % 2 == 0 && action_values[0] < 20) {
#ifndef TH123_MATCH_RETAIL_LAYOUT
                story_parameter = 2;
#endif
                switch (g_Difficulty) {
                case 3: story_parameter = 0; break;
                case 2:
                case 1: story_parameter = 1; break;
                case 0: story_parameter = 2; break;
                }
                float shot[3];
                shot[0] = action_values[0] * 18;
                shot[1] = 3;
                shot[2] = story_parameter;
                FrozenKnife(*this, shot, 350);
                PlayCharacterSound(0);
                switch (g_Difficulty) {
                case 3:
                case 2:
                    shot[0] = action_values[0] * 18 + 9;
                    shot[1] = 3;
                    shot[2] = story_parameter;
                    FrozenKnife(*this, shot, 400);
                    break;
                }
                action_values[0] += 1.0f;
            }
        }
        if (sequence == 4 && sequence_time >= 8) {
            NextSequence();
        }
        if (Advance()) {
            SetAction(kStoryIdle);
            return;
        }
        return;
    }
    case 770:
        story::ShowCard(*this);
        return;
    case 795:
        story::Fall(*this, true);
        return;
    case action_start::kStoryEntrance:
        if (sequence < 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                PlayCommonSound(30);
                SetSequence(3);
                position.x = 480;
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        AdvanceOrIdle(*this);
        return;
    case action_start::kStoryAppearance:
        if (sequence == 1 && sequence_time >= 60) {
            NextSequence();
            return;
        }
        if (Advance()) {
            SetAction(kStoryIdle);
            return;
        }
        if (!sequence && EnteredFrame(*this, 1)) {
            float trail[3];
            trail[0] = 10;
            trail[1] = 0;
            trail[2] = 6;
            Spawn(813, position.x, position.y, direction, 1, trail, 3);
            trail[0] = -10;
            trail[2] = 7;
            Spawn(813, position.x, position.y, direction, 1, trail, 3);
            PlayCharacterSound(13);
        }
        return;
    default:
        UpdateCommonAction();
        return;
    }
    Advance();
}

#pragma inline_depth()
