#include "fighters/komachi.h"

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/flight_update.h"
#include "fighters/komachi_attacks.h"
#include "fighters/komachi_skills.h"
#include "fighters/komachi_spells.h"
#include "fighters/komachi_story.h"
#include "fighters/spell_update.h"
#include "fighters/story_update.h"

namespace {

using namespace action_update;

__forceinline void StoryBreak(Komachi& fighter) {
    fighter.unknown_6e4 = fighter.unknown_6e8 - fighter.accumulated_damage;
    if (fighter.unknown_6e4 <= 0 && fighter.action >= Character::kStoryIdle &&
        fighter.unknown_7f6 == 1) {
        if ((fighter.direction == 1 && fighter.position.x > fighter.opponent->position.x) ||
            (fighter.direction == -1 && fighter.position.x < fighter.opponent->position.x)) {
            fighter.direction = -fighter.direction;
        }
        fighter.SetAction(149);
        fighter.unknown_7f6 = 0;
        fighter.unknown_6f4 = 0;
        fighter.CreateEffect(68, fighter.position.x, fighter.position.y + 100,
                             fighter.direction, 1);
    }
}

__forceinline void Wakeup(Komachi& fighter, float speed) {
    if (!fighter.sequence || fighter.sequence == 3) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(3);
            return;
        }
    }
    if (FinishWakeup(fighter)) {
        return;
    }
    if (fighter.sequence == 3 && fighter.frame == 1 && !fighter.frame_time) {
        FaceAfterWakeup(fighter);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.y = 6;
        fighter.speed.x = speed;
        fighter.gravity.y = 0.35f;
    }
}

// Guard escapes have a longer minimum run and cannot cancel into the
// ordinary dash's jump follow-ups.
__forceinline void ForwardDash(Komachi& fighter, bool escape) {
    fighter.CheckLedge();
    fighter.preserve_speed = true;
    fighter.Advance();
    if (fighter.sequence == 1) {
        DashDust(fighter, false);
        if (!escape && fighter.input.vertical < 0) {
            if (fighter.input.horizontal * fighter.direction > 0) {
                fighter.SetAction(212);
            } else {
                fighter.SetAction(211);
            }
            return;
        }
        ++fighter.action_data[0];
        if ((fighter.direction * fighter.input.horizontal <= 0 &&
             fighter.action_data[0] > (escape ? 15 : 9)) || fighter.action_data[0] > 45) {
            fighter.SetAction(Character::kDashStop);
            return;
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetHorizontalSpeed(escape ? 5.0f : 10.0f);
        DashBurst(fighter, 80, 80);
    }
}

__forceinline void BackDash(Komachi& fighter) {
    if (!fighter.sequence || fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 3) {
        fighter.speed.x += 2;
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
    }
    if (!fighter.IsGrounded()) {
        DashDust(fighter, true);
    }
    if (fighter.sequence < 3) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.speed.y = 0;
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
    if (EnteredSequence(fighter, 1)) {
        fighter.SetHorizontalSpeed(-12);
        fighter.speed.y = 4;
        fighter.gravity.y = 0.4f;
        BackDashBurst(fighter, 80);
    }
}

__forceinline void AirDash(Komachi& fighter, bool back, bool escape) {
    if (back && !escape) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.frame_time = 0;
            fighter.SetAction(Character::kLand);
            return;
        }
    } else if ((!back || fighter.sequence > 0) && EndAirDash(fighter)) {
        return;
    }
    if (back ? (escape ? fighter.sequence >= 2 : fighter.sequence < 3)
        : (fighter.sequence == 1 || (!escape && fighter.sequence == 2))) {
        DashDust(fighter, back);
    }
    if (fighter.Advance() && escape) {
        fighter.SetAction(Character::kFalling);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetHorizontalSpeed(back ? -11.0f : 11.0f);
        fighter.speed.y = back ? 4.0f : -1.0f;
        fighter.gravity.y = 0.5f;
        if (back) {
            BackDashBurst(fighter, 120);
        } else {
            DashBurst(fighter, 80, 110);
        }
    }
    if ((back && !escape && fighter.sequence == 2 && EnteredFrame(fighter, 3)) ||
        ((!back || escape) && EnteredSequence(fighter, escape ? 3 : 2))) {
        fighter.TurnKeepingSpeed();
    }
}

// Forward and backward high jumps leave the falling velocity uncapped.
// The guard escapes apply the graze check after gravity and the cap.
__forceinline void HighJumpMotion(Komachi& fighter, float x, float y, float gravity,
                                  bool escape, bool cap) {
    if (!escape && (fighter.IsGrounded() || fighter.speed.y > 0)) {
        fighter.graze_time = 2;
    }
    if (fighter.sequence > 0) {
        fighter.speed.y -= fighter.gravity.y;
        if (cap && fighter.speed.y < -20) {
            fighter.speed.y = -20;
        }
    }
    if (escape && (fighter.IsGrounded() || fighter.speed.y > 0)) {
        fighter.graze_time = 2;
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

__forceinline void TakeOff(Komachi& fighter, float x, float y, float gravity,
                           bool escape, bool cap) {
    if (!fighter.sequence) {
        fighter.CheckLedge();
    }
    if (fighter.IsLanding()) {
        Land(fighter);
        return;
    }
    HighJumpMotion(fighter, x, y, gravity, escape, cap);
}

__forceinline void SteerFlight(Komachi& fighter, bool homing) {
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

void Komachi::Update() {
    using namespace action_update;
    using namespace komachi_update;

    center_x = 0;
    center_y = 106;
    if (control_mode == kStoryOpponent && cards > 0) {
        // Both card groups check the same damage threshold before hit stop.
        switch (hand[0].id) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
            StoryBreak(*this);
            break;
        case 5:
        case 6:
        case 7:
        case 8:
            StoryBreak(*this);
            break;
        }
    }
    if (spirit_trigger_time > 0) {
        --spirit_trigger_time;
    } else {
        spirit_trigger_time = 0;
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
        SetHorizontalSpeed(4.5f);
        break;
    case kWalkBack:
        CheckLedge();
        SetHorizontalSpeed(-4.5f);
        break;
    case kJump:
        Jump(*this, 0, 15, 0.6f);
        return;
    case kJumpForward:
        Jump(*this, 4.5f, 15, 0.6f);
        return;
    case kJumpBack:
        Jump(*this, -4.5f, 15, 0.6f);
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
        Wakeup(*this, 12.5f);
        return;
    case 198:
        Wakeup(*this, -12.5f);
        return;
    case kLastWakeup:
        CheckLedge();
        if (FinishWakeup(*this)) {
            return;
        }
        if (!sequence && frame == 12 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        return;

    // Dashes and jumps
    case kDashForward:
        ForwardDash(*this, false);
        return;
    case kDashBack:
        BackDash(*this);
        return;
    case kAirDashForward:
        AirDash(*this, false, false);
        return;
    case kAirDashBack:
        AirDash(*this, true, false);
        return;
    case kDashStop:
        CheckLedge();
        BrakeSlide(*this, 0.5f);
        if (Advance()) {
            SetAction(kIdle);
            Stop();
            preserve_speed = false;
        }
        return;
    case kJumpCancel:
        TakeOff(*this, 0, 20, 0.65f, false, true);
        return;
    case kJumpCancelForward:
        TakeOff(*this, 8, 16, 0.6f, false, false);
        return;
    case kJumpCancelBack:
        TakeOff(*this, -8, 16, 0.6f, false, false);
        return;
    case 211:
        TakeOff(*this, 2, 20, 0.65f, false, false);
        return;
    // Keep this exit local so VC8 shares the landing code with action 9.
    case 212:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        if (IsGrounded() || speed.y > 0) {
            graze_time = 2;
        }
        if (sequence > 0) {
            speed.y -= gravity.y;
        }
        if (sequence == 1 && speed.y < 4) {
            SetSequence(2);
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(8);
            speed.y = 16;
            gravity.y = 0.6f;
            preserve_speed = false;
            CreateEffect(63, position.x, position.y, direction, 1);
        }
        return;

    // Flight and guard escapes
    case kFlight:
        if (!flight_update::AdvanceFlight(*this)) {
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
        flight_update::LandFlight(*this);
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
            SteerFlight(*this, true);
            if (flight_update::CanRecover(*this, 20)) {
                flight_update::BeginRecovery(*this);
                return;
            }
        }
        flight_update::LandFlight(*this);
        return;
    case kEscapeDown:
        TakeOff(*this, 0, 20, 0.65f, true, true);
        return;
    case 221:
        TakeOff(*this, 8, 16, 0.6f, true, true);
        return;
    case kEscapeDownBack:
        TakeOff(*this, -8, 16, 0.6f, true, true);
        return;
    case kEscapeForward:
        ForwardDash(*this, true);
        return;
    case kEscapeBack: {
        if (!sequence || sequence == 3) {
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
                speed.y = 0;
                position.y = GroundHeight();
                SetSequence(3);
                return;
            }
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            speed.x = 0;
            return;
        }
        if (EnteredSequence(*this, 1) && !action_data[0]) {
            action_data[0] = 1;
            SetHorizontalSpeed(-10.0f);
            speed.y = 4;
            gravity.y = 0.4f;
            BackDashBurst(*this, 80);
        }
        return;
    }
    case kEscapeAirBack:
        AirDash(*this, true, true);
        return;
    case kEscapeAirForward:
        if (EndAirDash(*this)) {
            return;
        }
        if (sequence == 1) {
            DashDust(*this, false);
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(11);
            speed.y = -1;
            gravity.y = 0.5f;
            DashBurst(*this, 80, 110);
        }
        if (EnteredSequence(*this, 3)) {
            TurnKeepingSpeed();
        }
        return;

    // Ground attacks and aerial swings
    case 300:
    case 330:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        OpeningStrike(*this, false);
        return;
    case 301:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        OpeningStrike(*this, true);
        return;
    case 302:
        ChargedSwing(*this, false);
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
            PlayCommonSound(27);
        }
        return;
    case 304:
        ChargedSwing(*this, true);
        return;
    case 305:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame >= 2) {
            BrakeForward(*this, 0.75f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 2)) {
            PlayCommonSound(28);
        }
        return;
    case 306:
        AerialSwing(*this, 4, 28);
        return;
    case 307:
        if (!sequence) {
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
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
        }
        if (!sequence && EnteredFrame(*this, 4)) {
            PlayCommonSound(29);
        }
        return;
    case 308:
        AerialSwing(*this, 5, 29);
        return;
    case 309: {
        speed.y -= gravity.y;
        if (IsLanding()) {
            SetAction(Character::kLand);
            position.y = GroundHeight();
            gravity.y = 0;
            speed.y = 0;
            return;
        }
        AdvanceOrFall(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 5)) {
                if (speed.y < 8) {
                    speed.y = 8;
                }
                gravity.y = 0.5f;
            }
            if (EnteredFrame(*this, 6)) {
                PlayCommonSound(29);
            }
        }
        return;
    }
    case 310:
        if (!sequence) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                speed.y = 0;
                position.y = GroundHeight();
                NextSequence();
                return;
            }
        }
        if (sequence == 1) {
            CheckLedge();
            BrakeForward(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence && EnteredFrame(*this, 4)) {
            PlayCommonSound(29);
        }
        return;
    case 320:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (frame >= 7) {
            speed.x -= 0.5f;
        }
        if (speed.x < 0) {
            speed.x = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            speed.x = 10;
        }
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(28);
            preserve_speed = false;
        }
        if (EnteredFrame(*this, 7)) {
            speed.x *= 0.25f;
        }
        return;
    case 321:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence && EnteredFrame(*this, 4)) {
            PlayCommonSound(29);
        }
        return;
    case 322:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (preserve_speed) {
            BrakeSlide(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 8)) {
                PlayCommonSound(29);
                speed.x = 15;
            }
            if (EnteredFrame(*this, 10)) {
                speed.x = 0;
            }
        }
        return;

    // Ground and aerial coins
    case 400:
        GroundCoins(*this, kForwardCoins);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 3) && charging == 1) {
                NextSequence();
                CreateEffect(62, position.x - 35 * direction, position.y + 155, direction, 1);
                return;
            }
            if (EnteredFrame(*this, 5)) {
                StartCoins(*this, kForwardCoins, -30, 20);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 3)) {
            StartCoins(*this, kForwardCoins, -30, 20);
        }
        return;
    case 401:
        GroundCoins(*this, kLowCoins);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 3) && charging == 1) {
                NextSequence();
                CreateEffect(62, position.x - 35 * direction, position.y + 155, direction, 1);
                return;
            }
            if (EnteredFrame(*this, 5)) {
                StartCoins(*this, kLowCoins, -40, -20);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 3)) {
            StartCoins(*this, kLowCoins, -40, -20);
        }
        return;
    case 402:
        CheckLedge();
        if (!input.buttons[1]) {
            charging = false;
        }
        if (action_data[0] == 1 && !sequence) {
            ThrowCoins(*this, kRisingCoins, 8, 5, 160);
        }
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kCrouching);
            return;
        }
        if (!sequence && EnteredFrame(*this, 5)) {
            StartCoins(*this, kRisingCoins, -80, -45);
        }
        return;
    case 404:
        if (sequence == 2) {
            CheckLedge();
        }
        if (!input.buttons[1]) {
            charging = false;
        }
        speed.y -= gravity.y;
        if (sequence < 2 && IsLanding()) {
            SetSequence(2);
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        if (action_data[0] == 1) {
            if (!sequence) {
                ThrowCoins(*this, kAirCoins, 6, 105, 162);
            }
            if (sequence == 1) {
                ThrowCoins(*this, kAirCoins, 10, 105, 162);
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1) || EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 3) && charging == 1) {
                NextSequence();
                CreateEffect(62, position.x - 20 * direction, position.y + 145, direction, 1);
                return;
            }
            if (EnteredFrame(*this, 8)) {
                StartCoins(*this, kAirCoins, -30, 20);
            }
            if (EnteredFrame(*this, 12)) {
                gravity.y = 0.5f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 6)) {
                StartCoins(*this, kAirCoins, -30, 20);
            }
            if (EnteredFrame(*this, 10)) {
                gravity.y = 0.5f;
            }
        }
        return;
    case 405:
        if (sequence == 2) {
            CheckLedge();
        }
        if (!input.buttons[1]) {
            charging = false;
        }
        speed.y -= gravity.y;
        if (sequence < 2 && IsLanding()) {
            SetSequence(2);
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        if (action_data[0] == 1 && !sequence) {
            ThrowCoins(*this, kStraightCoins, 10, 100, 160);
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1) || EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                StartCoins(*this, kStraightCoins, 0, 0);
            }
            if (EnteredFrame(*this, 12)) {
                gravity.y = 0.5f;
            }
        }
        return;
    case 406:
        if (sequence == 2) {
            CheckLedge();
        }
        if (!input.buttons[1]) {
            charging = false;
        }
        speed.y -= gravity.y;
        if (sequence < 2 && IsLanding()) {
            SetSequence(2);
            gravity.y = 0;
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        if (action_data[0] == 1) {
            if (!sequence) {
                ThrowCoins(*this, kDivingCoins, 6, 75, 110);
            }
            if (sequence == 1) {
                ThrowCoins(*this, kDivingCoins, 10, 75, 110);
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1) || EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 3) && charging == 1) {
                NextSequence();
                CreateEffect(62, position.x - 20 * direction, position.y + 190, direction, 1);
                return;
            }
            if (EnteredFrame(*this, 6)) {
                StartCoins(*this, kDivingCoins, 20, 60);
            }
            if (EnteredFrame(*this, 9)) {
                gravity.y = 0.5f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 3)) {
                StartCoins(*this, kDivingCoins, 20, 50);
            }
            if (EnteredFrame(*this, 7)) {
                gravity.y = 0.5f;
            }
        }
        return;
    case 408:
        CheckLedge();
        BrakeForward(*this, 0.35f);
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (EnteredFrame(*this, 4)) {
            PlayCommonSound(29);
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

    // Spirit shots
    case 410:
        SpiritShot(*this, false);
        return;
    case 411:
        GroundFan(*this);
        return;
    case 412:
        SpiritCharge(*this);
        return;
    case 414:
        SpiritShot(*this, true);
        return;
    case 415:
        if (sequence == 2) {
            CheckLedge();
        }
        speed.y -= gravity.y;
        if (sequence < 2 && IsLanding()) {
            SetSequence(2);
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        if (!input.buttons[2]) {
            charging = false;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kFalling);
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4) && charging) {
                NextSequence();
                CreateEffect(62, position.x - 62 * direction, position.y + 180, direction, 1);
                return;
            }
            if (EnteredFrame(*this, 7)) {
                ReleaseSpirits(*this, true, false, false);
            }
            if (EnteredFrame(*this, 12)) {
                gravity.y = 0.5f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 7)) {
                ReleaseSpirits(*this, true, false, true);
            }
            if (EnteredFrame(*this, 12)) {
                gravity.y = 0.5f;
            }
        }
        return;
    case 416:
        if (sequence == 2) {
            CheckLedge();
        }
        speed.y -= gravity.y;
        if (sequence < 2 && IsLanding()) {
            SetSequence(2);
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        if (!input.buttons[2]) {
            charging = false;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kFalling);
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4) && charging) {
                NextSequence();
                CreateEffect(62, position.x - 104 * direction, position.y + 224, direction, 1);
                return;
            }
            if (EnteredFrame(*this, 9)) {
                ReleaseSpirits(*this, true, true, false);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 9)) {
            ReleaseSpirits(*this, true, true, true);
        }
        return;
    case 418:
        CheckLedge();
        BrakeForward(*this, 0.5f);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 8)) {
            PlayCommonSound(29);
            preserve_speed = false;
        }
        return;

    // Skills
    case 500:
        GroundSpirit(*this, false);
        return;
    case 501:
        GroundSpirit(*this, true);
        return;
    case 505:
        SpiritField(*this);
        return;
    case 506: {
        CheckLedge();
        skill_index = 4;
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 10)) {
                float args[3] = {0, 0, 2};
                PlaceSpirit(*this, 175, 75, args);
                if (skill_levels[4] >= 4) {
                    args[2] = 5;
                    PlaceSpirit(*this, 175, 75, args);
                }
                CoinRing(*this, 120, 60, 30, 10, args);
                SkillCost(*this);
                PlayCharacterSound(16);
            }
        }
        return;
    }
    case 507:
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence <= 1) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        skill_index = 4;
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1) || EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 5)) {
                float args[3] = {0, 0, 0};
                PlaceSpirit(*this, 105, 20, args);
                if (skill_levels[4] >= 4) {
                    args[2] = 3;
                    PlaceSpirit(*this, 105, 20, args);
                }
                SkillCost(*this);
                PlayCharacterSound(16);
            }
            if (EnteredFrame(*this, 12)) {
                gravity.y = 0.25f;
            }
        }
        return;
    case 508:
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence <= 1) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        skill_index = 4;
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1) || EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 5)) {
                float args[3] = {0, 0, 1};
                PlaceSpirit(*this, 75, 0, args);
                if (skill_levels[4] >= 4) {
                    args[2] = 4;
                    PlaceSpirit(*this, 75, 0, args);
                }
                SkillCost(*this);
                PlayCharacterSound(16);
            }
            if (EnteredFrame(*this, 11)) {
                gravity.y = 0.25f;
            }
        }
        return;
    case 510:
        SpiritFromEdge(*this, false);
        return;
    case 511:
        SpiritFromEdge(*this, true);
        return;
    case 520:
        SpiritRain(*this, 20);
        return;
    case 521:
        SpiritRain(*this, 25);
        return;
    case 525:
        CoinSpin(*this, false);
        return;
    case 526:
        CoinSpin(*this, true);
        return;

    // The light and heavy rushes reverse the follow-up buttons.
    case 530: {
        if (!MoveRush(*this, false)) {
            return;
        }
        if (sequence == 6 || sequence == 8) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(4);
                return;
            }
        }
        if (Advance()) {
            SetAction(Character::kFalling);
            return;
        }
        RushCues(*this);
        if (EnteredSequence(*this, 4)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 5)) {
            SetAction(Character::kIdle);
            Stop();
            return;
        }
        if (EnteredSequence(*this, 6)) {
            RushJump(*this, 8);
        }
        if (EnteredSequence(*this, 7)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 8)) {
            RushJump(*this, 8);
        }
        return;
    }
    case 531: {
        if (!MoveRush(*this, true)) {
            return;
        }
        if (sequence == 6 || sequence == 8) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(4);
                return;
            }
        }
        if (Advance()) {
            SetAction(Character::kFalling);
            return;
        }
        RushCues(*this);
        if (EnteredSequence(*this, 4)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 5)) {
            SetAction(Character::kIdle);
            Stop();
            return;
        }
        if (EnteredSequence(*this, 6)) {
            RushJump(*this, 8);
        }
        if (EnteredSequence(*this, 7)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 8)) {
            RushJump(*this, 8);
        }
        return;
    }
    case 540:
        Exchange(*this, false);
        return;
    case 541:
        Exchange(*this, true);
        return;
    case 542:
        Exchange(*this, false);
        return;
    case 543: {
        skill_index = 2;
        if (sequence == 3) {
            CheckLedge();
        }
        AdvanceOrFall(*this);
        if (sequence == 1) {
            WaitForExchange(*this);
        }
        if (EnteredSequence(*this, 2)) {
            SwapPlaces(*this);
        }
        if (EnteredSequence(*this, 3) && !IsGrounded()) {
            SetSequence(4);
            return;
        }
        if (EnteredSequence(*this, 4)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence && EnteredFrame(*this, 2)) {
            float args[3] = {0, 0, 0};
            ExchangeMarker(*this, args, false, -1);
            args[1] = 1;
            ExchangeMarker(*this, args, false, -1);
        }
        if (sequence == 4 && EnteredFrame(*this, 1)) {
            gravity.y = 0.5f;
        }
        return;
    }
    case 545:
        Seal(*this, false);
        return;
    case 546:
        Seal(*this, true);
        return;

    // Recoil and its level-dependent follow-up
    case 550: {
        CheckLedge();
        skill_index = 10;
        if (!input.buttons[1]) {
            charging = false;
        }
        if (!sequence && frame >= 4) {
            BuildRecoil(*this);
            ApplyRecoil(*this);
        }
        if (sequence == 1) {
            BuildRecoil(*this);
            if (!(sequence_time % 3)) {
                ChargeParticle(*this);
            }
            ApplyRecoil(*this);
            if (sequence_time >= 4) {
                if (!charging || sequence_time >= 90) {
                    NextSequence();
                    collision = AttackObject::kNoContact;
                    return;
                }
                if (input.buttons[2] > 0) {
                    short follow = 3;
                    if (skill_levels[10] >= 2) {
                        follow = 4;
                    }
                    if (skill_levels[10] >= 3) {
                        follow = 5;
                    }
                    SetSequence(follow);
                    collision = AttackObject::kNoContact;
                    return;
                }
            }
        }
        ReleaseRecoil(*this);
        return;
    }
    case 551: {
        CheckLedge();
        skill_index = 10;
        if (!input.buttons[2]) {
            charging = false;
        }
        if (!sequence && frame >= 4) {
            BuildRecoil(*this);
            ApplyRecoil(*this);
        }
        if (sequence == 1) {
            BuildRecoil(*this);
            if (!(sequence_time % 3)) {
                ChargeParticle(*this);
            }
            ApplyRecoil(*this);
            if (sequence_time >= 4) {
                if (!charging || sequence_time >= 90) {
                    NextSequence();
                    collision = AttackObject::kNoContact;
                    return;
                }
                if (input.buttons[2] > 0) {
                    short follow = 3;
                    if (skill_levels[10] >= 2) {
                        follow = 4;
                    }
                    if (skill_levels[10] >= 3) {
                        follow = 5;
                    }
                    SetSequence(follow);
                    collision = AttackObject::kNoContact;
                    return;
                }
            }
        }
        ReleaseRecoil(*this);
        return;
    }
    case 560:
        AimedFan(*this, false);
        return;
    case 561:
        AimedFan(*this, true);
        return;
    // Both air fans retain the slot 4 test. Each arm emits the same
    // projectile with the same parameters in this version.
    case 562:
        if (sequence == 5) {
            CheckLedge();
        }
        skill_index = 3;
        speed.y -= gravity.y;
        if (position.y + speed.y <= GroundHeight() && speed.y < 0 && sequence < 5) {
            SetSequence(5);
            gravity.y = 0;
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        if (sequence < 2 && !input.buttons[2]) {
            charging = false;
        }
        if (action_data[0] > 0 && (sequence == 2 || sequence == 3)) {
            if (action_data[0] % 4 == 1) {
                GainCardGauge(10);
                collision = AttackObject::kHitContact;
                AimAirFan(*this);
                PlayCharacterSound(9);
                if (action_data[4] == 1) {
                    AirFanShot(*this);
                } else {
                    AirFanShot(*this);
                }
            }
            ++action_data[0];
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 5)) {
            SetAction(Character::kFalling);
            return;
        }
        if (sequence == 1 && sequence_time > 4 &&
            (!charging || sequence_time > 25)) {
            NextSequence();
        }
        if (EnteredSequence(*this, 1)) {
            if (charging == 1) {
                CreateEffect(62, position.x - 23 * direction,
                             position.y + 107, direction, 1);
            }
            float args[3] = {0, 0, 4};
            Spawn(808, position.x - 23 * direction,
                  position.y + 107, direction, 1, args, 3);
        }
        if (sequence == 2 && frame == 2 && !frame_time) {
            action_data[0] = 1;
            SpendSpirit(200, 120);
        }
        if (sequence == 3 &&
            ((sequence_time > 10 && !charging) || sequence_time > 25)) {
            NextSequence();
        }
        if (sequence == 4 && EnteredFrame(*this, 5)) {
            gravity.y = 0.6f;
        }
        return;
    case 565:
        WideFan(*this, 1);
        return;
    case 566:
        WideFan(*this, 2);
        return;
    case 567:
        if (sequence == 5) {
            CheckLedge();
        }
        skill_index = 7;
        speed.y -= gravity.y;
        if (position.y + speed.y <= GroundHeight() && speed.y < 0 && sequence < 5) {
            SetSequence(5);
            gravity.y = 0;
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        if (sequence < 2 && !input.buttons[2]) {
            charging = false;
        }
        if (sequence == 2 && frame == 2 && !frame_time) {
            AimAirFan(*this);
            PlayCharacterSound(29);
            collision = AttackObject::kHitContact;
            SpendSpirit(200, 60);
            GainCardGauge(50);
            float args[3] = {0, 0, 0};
            if (action_data[4] == 1) {
                Spawn(824, position.x + 48 * direction,
                      position.y + 104, direction, 1, args, 3);
            } else {
                Spawn(824, position.x + 48 * direction,
                      position.y + 104, direction, 1, args, 3);
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            float args[3] = {0, 0, 4};
            Spawn(824, position.x - 48 * direction,
                  position.y + 104, direction, 1, args, 3);
        }
        if (EnteredSequence(*this, 5)) {
            SetAction(Character::kFalling);
            return;
        }
        if (sequence == 1 && sequence_time > 10 &&
            (!charging || sequence_time > 25)) {
            NextSequence();
        }
        if (sequence == 3 && sequence_time > 40) {
            NextSequence();
        }
        if (sequence == 4 && EnteredFrame(*this, 5)) {
            gravity.y = 0.6f;
        }
        return;
    case 570:
        CoinBurst(*this, false);
        return;
    case 571:
        CoinBurst(*this, true);
        return;

    // Spell cards
    case 600: {
        if (!MoveSpellRush(*this, false)) {
            return;
        }
        if (sequence == 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                NextSequence();
                return;
            }
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            Stop();
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 2)) {
                CastSpell(*this, 0, 100);
            }
            if (EnteredFrame(*this, 11)) {
                speed.x = 5;
                gravity.x = 1;
                PlayCharacterSound(50);
            }
        }
        if (EnteredSequence(*this, 3)) {
            speed.x = -10.0f;
            speed.y = 8;
            gravity.y = 0.75f;
        }
        return;
    }
    case 601:
        LifeSpell(*this, false);
        return;
    case 602: {
        SetSpellBackground(4, 2);
        CheckLedge();
        if (action_data[0] == 1 && !sequence) {
            if (!(action_data[1] % 5)) {
                collision = AttackObject::kHitContact;
                AimSpirit(*this, -10, 10);
                PlayCharacterSound(14);
                const short shot = action_data[2];
                if (shot < 5) {
                    float args[3];
                    args[0] = action_values[2] - action_data[2] * 18.0f + 25;
                    args[1] = 7;
                    args[2] = 0;
                    Spawn(852, position.x + 90 * direction,
                          position.y + 180, direction, 1, args, 3);
                    ++action_data[2];
                }
            }
            ++action_data[1];
        }
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 2)) {
                CastSpell(*this, 0, 140);
            }
            if (EnteredFrame(*this, 4)) {
                action_data[0] = 1;
            }
        }
        return;
    }
    case 603: {
        if (!MoveSpellRush(*this, true)) {
            return;
        }
        if (sequence == 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                NextSequence();
                return;
            }
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            Stop();
        }
        if (!sequence) {
            if (EnteredFrame(*this, 2)) {
                CastSpell(*this, 0, 100);
            }
        }
        if (EnteredSequence(*this, 3)) {
            speed.x = -3.0f;
            speed.y = 8;
            gravity.y = 0.75f;
        }
        return;
    }
    case 604:
        LifeSpell(*this, true);
        return;
    case 605: {
        SetSpellBackground(4, 2);
        CheckLedge();
        if (action_data[0] == 1 && !sequence) {
            if (!(action_data[1] % 5)) {
                PlayCharacterSound(14);
                const short shot = action_data[2];
                if (shot < 6) {
                    float args[3];
                    args[0] = 15.0f - action_data[2] * 60.0f;
                    args[1] = 7;
                    args[2] = 0;
                    Spawn(855, position.x + 90 * direction,
                          position.y + 180, direction, 1, args, 3);
                    ++action_data[2];
                }
            }
            ++action_data[1];
        }
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 2)) {
                CastSpell(*this, 0, 140);
            }
            if (EnteredFrame(*this, 4)) {
                action_data[0] = 1;
            }
        }
        return;
    }
    case 606:
        SetSpellBackground(4, 2);
        CheckLedge();
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 7)) {
                CastSpell(*this, -102, 164);
            }
            if (EnteredFrame(*this, 10)) {
                float args[3] = {0, -80, 0};
                Spawn(856, opponent->position.x, 1000, direction, 1, args, 3);
                PlayCharacterSound(53);
            }
        }
        return;
    case 607:
        SetSpellBackground(4, 2);
        CheckLedge();
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            CastSpell(*this, -117, 162);
        }
        if (sequence == 2 && EnteredFrame(*this, 3)) {
            ShakeCamera(7);
            PlayCharacterSound(20);
            float args[3];
            CoinRing(*this, 180, 30, 30, 10, args);
            args[0] = 0;
            args[1] = 0;
            args[2] = 0;
            Spawn(857, position.x, position.y, direction, 1, args, 3);
        }
        return;
    case 611:
        SetSpellBackground(4, 2);
        CheckLedge();
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
        }
        if (!sequence) {
            if (EnteredFrame(*this, 5)) {
                CastSpell(*this, -97, 122);
            }
            if (EnteredFrame(*this, 10)) {
                float args[3] = {0, 10, 0};
                Spawn(861, position.x + 200 * direction, position.y, direction, 1, args, 3);
                args[2] = 4;
                Spawn(861, position.x + 200 * direction, position.y, direction, -1, args, 3);
                PlayCharacterSound(10);
            }
        }
        return;
    case 695:
        SystemCard(*this, 5);
        return;
    case 696:
        CheckLedge();
        OpeningStrike(*this, true);
        return;

    // Story actions
    case 710:
        StorySpirits(*this);
        return;
    case 711:
        StoryCoins(*this);
        return;
    case 720:
        StorySeal(*this);
        return;
    case 730:
        StoryRing(*this);
        return;
    case 732:
        StoryExchange(*this);
        return;
    case 770:
        story::ShowCard(*this, 8);
        return;
    case 795:
        if (!sequence) {
            speed.y -= 0.3f;
            if (IsLanding()) {
                SetSequence(1);
                PlayCommonSound(30);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        story::AdvanceStory(*this);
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
