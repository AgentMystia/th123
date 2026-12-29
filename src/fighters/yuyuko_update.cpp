#include "fighters/yuyuko.h"

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/flight_update.h"
#include "fighters/yuyuko_attacks.h"
#include "fighters/yuyuko_skills.h"
#include "fighters/yuyuko_spells.h"
#include "fighters/yuyuko_story.h"
#include "fighters/spell_update.h"
#include "fighters/story_update.h"

namespace {

using namespace action_update;

__forceinline void ForwardDash(Yuyuko& fighter, bool escape) {
    fighter.CheckLedge();
    fighter.preserve_speed = true;
    if (fighter.speed.x > 6) {
        fighter.speed.x -= 0.5f;
        if (fighter.speed.x < 6) {
            fighter.speed.x = 6;
        }
    }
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
             fighter.action_data[0] > (escape ? 15 : 5)) || fighter.action_data[0] > 60) {
            fighter.SetAction(Character::kDashStop);
            return;
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetHorizontalSpeed(escape ? 7.5f : 15.0f);
        DashBurst(fighter, 80, 80);
    }
}

__forceinline void BackDash(Yuyuko& fighter) {
    if (fighter.sequence == 0 || fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    if (!fighter.IsGrounded()) {
        DashDust(fighter, true);
    }
    if (fighter.sequence < 4) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(4);
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        fighter.speed.x = 0;
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetHorizontalSpeed(-10);
        fighter.speed.y = 2;
        fighter.gravity.y = 0.2f;
        BackDashBurst(fighter, 80);
    }
}

__forceinline void AirDash(Yuyuko& fighter, bool back, bool escape) {
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding()) {
        fighter.Stop();
        fighter.position.y = fighter.GroundHeight();
        fighter.SetAction(Character::kLand);
        return;
    }
    if (back ? fighter.sequence < (escape ? 3 : 2) :
        (fighter.sequence == 1 || fighter.sequence == 2)) {
        DashDust(fighter, back);
    }
    if (fighter.Advance() && escape) {
        fighter.SetAction(Character::kFalling);
    }
    if (back) {
        if (!fighter.sequence && EnteredFrame(fighter, 1)) {
            fighter.SetHorizontalSpeed(-7.5f);
            fighter.speed.y = 3.5f;
            fighter.gravity.y = 0.45f;
            BackDashBurst(fighter, 120);
        }
        if (fighter.sequence == (escape ? 0 : 1) &&
            EnteredFrame(fighter, escape ? 9 : 2)) {
            fighter.TurnKeepingSpeed();
        }
    } else {
        if (EnteredSequence(fighter, 1)) {
            fighter.action_data[0] = 0;
            fighter.SetHorizontalSpeed(7.5f);
            fighter.speed.y = 3.5f;
            fighter.gravity.y = 0.45f;
            DashBurst(fighter, 80, 110);
        }
        if (fighter.sequence == 2 && EnteredFrame(fighter, 5)) {
            fighter.TurnKeepingSpeed();
        }
    }
}

__forceinline void TakeOff(Yuyuko& fighter, float x, float y, float gravity) {
    if (!fighter.sequence) {
        fighter.CheckLedge();
    }
    if (fighter.IsLanding()) {
        Land(fighter);
        return;
    }
    HighJump(fighter, x, y, gravity);
}

// Her regular flight also wraps the current heading before turning.
__forceinline void SteerWrapped(CharacterEx& fighter, float turn, float weather_turn) {
    ++fighter.action_data[3];
    fighter.action_data[2] = fighter.action_data[1] - static_cast<short>(fighter.action_values[1]);
    if (fighter.action_data[2] > 180) {
        fighter.action_data[2] -= 360;
    }
    if (fighter.action_data[2] < -180) {
        fighter.action_data[2] += 360;
    }
    if (fighter.action_values[1] > 180) {
        fighter.action_values[1] -= 360;
    }
    if (fighter.action_values[1] < -180) {
        fighter.action_values[1] += 360;
    }
    if (fighter.action_data[2] > 0) {
        if (fighter.weather == Character::kFreeGuardEscape) {
            fighter.action_values[1] += weather_turn;
        } else {
            fighter.action_values[1] += turn;
        }
    }
    if (fighter.action_data[2] < 0) {
        if (fighter.weather == Character::kFreeGuardEscape) {
            fighter.action_values[1] -= weather_turn;
        } else {
            fighter.action_values[1] -= turn;
        }
    }
    fighter.speed.x = Cos(fighter.action_values[1]) * fighter.action_values[0];
    fighter.speed.y = Sin(fighter.action_values[1]) * fighter.action_values[0];
    if (fighter.position.y > 680 && fighter.speed.y > 0) {
        fighter.speed.y = 0;
    }
}

__forceinline void RecoverFrame(Yuyuko& fighter, short sequence) {
    fighter.action_data[0] = fighter.frame;
    if (fighter.direction == 1) {
        if (fighter.position.x > fighter.opponent->position.x) {
            fighter.direction = -fighter.direction;
            fighter.speed.x = -fighter.speed.x;
            fighter.SetSequence(sequence);
            fighter.SetFrame(fighter.action_data[0]);
        } else {
            fighter.SetSequence(sequence);
            fighter.SetFrame(fighter.action_data[0]);
        }
    } else {
        if (fighter.position.x < fighter.opponent->position.x) {
            fighter.direction = -fighter.direction;
            fighter.speed.x = -fighter.speed.x;
            fighter.SetSequence(sequence);
            fighter.SetFrame(fighter.action_data[0]);
        } else {
            fighter.SetSequence(sequence);
            fighter.SetFrame(fighter.action_data[0]);
        }
    }
}

__forceinline void Flight(Yuyuko& fighter) {
    if (fighter.Advance()) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCommonSound(31);
        if (fighter.action_values[1] >= 135 || fighter.action_values[1] <= -135) {
            fighter.SetSequence(6);
            return;
        }
        if (fighter.action_values[1] > 45 || fighter.action_values[1] < -45) {
            fighter.SetSequence(4);
            return;
        }
    }
    if (EnteredSequence(fighter, 9)) {
        fighter.SetSequence(5);
    }
    if (EnteredSequence(fighter, 10)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (EnteredSequence(fighter, 11)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    flight_update::ReadDirection(fighter);
    if (fighter.sequence == 9 || fighter.sequence == 10 || fighter.sequence == 11) {
        fighter.speed.y -= fighter.gravity.y;
    }
    if (fighter.sequence > 0 && fighter.sequence < 9) {
        SteerWrapped(fighter, 5, 6);
        if (fighter.weather == Character::kFreeGuardEscape) {
            fighter.SpendSpirit(4, 1);
        } else {
            fighter.SpendSpirit(8, 1);
        }
        if (fighter.sequence == 1 || fighter.sequence == 2) {
            if (fighter.action_values[1] > 60 || fighter.action_values[1] < -60) {
                fighter.SetSequence(3);
                return;
            }
        }
        if (fighter.sequence == 4 || fighter.sequence == 5) {
            if (fighter.action_values[1] <= 45 && fighter.action_values[1] >= -45) {
                fighter.SetSequence(1);
                return;
            }
            if (fighter.action_values[1] >= 135 || fighter.action_values[1] <= -135) {
                fighter.SetSequence(6);
                return;
            }
        }
        if (fighter.sequence == 6 || fighter.sequence == 7) {
            if (fighter.action_values[1] < 120 && fighter.action_values[1] > -120) {
                fighter.SetSequence(8);
                return;
            }
        }
        if (flight_update::CanRecover(fighter, 10)) {
            if (fighter.sequence == 1 || fighter.sequence == 2) {
                flight_update::Recover(fighter, 9, 9);
            }
            if (fighter.sequence == 3) {
                RecoverFrame(fighter, 9);
            }
            if (fighter.sequence == 4 || fighter.sequence == 5) {
                flight_update::Recover(fighter, 10, 10);
            }
            if (fighter.sequence == 6 || fighter.sequence == 7) {
                flight_update::Recover(fighter, 11, 11);
            }
            if (fighter.sequence == 8) {
                RecoverFrame(fighter, 11);
            }
            return;
        }
    }
    if (fighter.IsLanding()) {
        fighter.position.y = fighter.GroundHeight();
        fighter.speed.y = 0;
        fighter.gravity.y = 0;
        if (fighter.sequence < 9) {
            fighter.Reset();
            fighter.SetAction(215);
            return;
        }
        fighter.SetAction(Character::kLand);
        fighter.Stop();
    }
}

} // namespace

void Yuyuko::Update() {
    using namespace action_update;
    using namespace yuyuko_update;

    center_x = 0;
    center_y = 90;
    GuardEffect(*this, 57, 94, 60, 100);
    if (state[Yuyuko::kCaptureTimer] > 0) {
        if (--state[Yuyuko::kCaptureTimer] < 0) {
            state[Yuyuko::kCaptureTimer] = 0;
        }
        if (IsHit()) {
            state[Yuyuko::kCaptureTimer] = 0;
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
        SetHorizontalSpeed(4);
        break;
    case kWalkBack:
        CheckLedge();
        SetHorizontalSpeed(-4);
        break;
    case kJump:
        Jump(*this, 0, 12, 0.4f);
        return;
    case kJumpForward:
        Jump(*this, 4, 12, 0.4f);
        return;
    case kJumpBack:
        Jump(*this, -4, 12, 0.4f);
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
        WakeupRoll(*this, 11.5f, 8, 0.5f);
        return;
    case 198:
        WakeupRoll(*this, -11.5f, 8, 0.5f);
        return;
    case kLastWakeup:
        CheckLedge();
        if (FinishWakeup(*this, kCrouching)) {
            return;
        }
        if (!sequence && frame == 3 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        return;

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
    case kJumpCancel:
        TakeOff(*this, 0, 18.5f, 0.55f);
        return;
    case kJumpCancelForward:
        TakeOff(*this, 10, 13.5f, 0.5f);
        return;
    case kJumpCancelBack:
        TakeOff(*this, -10, 13.5f, 0.5f);
        return;
    case 211:
        TakeOff(*this, 2, 18.5f, 0.55f);
        return;
    case 212:
        TakeOff(*this, 10, 13.5f, 0.5f);
        return;
    // Regular flight follows the controls. Action 217 tracks a point above the rival.
    case kFlight:
        Flight(*this);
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
    case 217: {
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
            flight_update::Steer(*this, 2, 4);
            action_values[0] += 0.3f;
            if (action_values[0] > 9) {
                action_values[0] = 9;
            }
            if (weather == Character::kFreeGuardEscape) {
                SpendSpirit(4, 1);
            } else {
                SpendSpirit(8, 60);
            }
            flight_update::OrientSprite(*this);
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
    }
    case kEscapeDown:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 0, 18.5f, 0.55f);
        return;
    case 221:
        TakeOff(*this, 10, 13.5f, 0.5f);
        return;
    case kEscapeDownBack:
        TakeOff(*this, -10, 13.5f, 0.5f);
        return;
    case kEscapeForward:
        ForwardDash(*this, true);
        return;
    case kEscapeBack: {
        if (sequence == 0 || sequence == 4) {
            CheckLedge();
        }
        if (!IsGrounded()) {
            DashDust(*this, true);
        }
        if (sequence < 4) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(4);
                return;
            }
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            speed.x = 0;
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-10);
            speed.y = 2;
            gravity.y = 0.2f;
            BackDashBurst(*this, 80);
        }
        return;
    }
    case kEscapeAirBack:
        AirDash(*this, true, true);
        return;
    case kEscapeAirForward:
        AirDash(*this, false, true);
        return;

    case 300:
    case 330:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        StartGroundAttack(*this);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 2)) {
            AttackEffect(*this, 1);
        }
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(28);
            preserve_speed = false;
        }
        return;
    case 301:
        SlidingStrike(*this);
        return;
    case 302:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        StartGroundAttack(*this);
        HoldAttack(*this);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                if (charging) {
                    ChargeFlash(*this, 43, 162);
                    return;
                }
                AttackEffect(*this, 4);
                speed.x = 10;
                preserve_speed = false;
            }
            if (EnteredFrame(*this, 5)) {
                PlayCharacterSound(0);
            }
            if (frame >= 6) {
                BrakeForward(*this, 1.2f);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                speed.x = 10;
                preserve_speed = false;
                AttackEffect(*this, 4);
            }
            if (EnteredFrame(*this, 2)) {
                PlayCharacterSound(0);
            }
            if (frame >= 3) {
                BrakeForward(*this, 1.2f);
            }
        }
        return;
    case 303:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        StartLowAttack(*this);
        AdvanceLow(*this);
        if (EnteredFrame(*this, 1)) {
            PlayCommonSound(28);
            AttackEffect(*this, 2);
        }
        return;
    case 304:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        StartLowAttack(*this);
        HoldAttack(*this);
        AdvanceLow(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kCrouching);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 3)) {
                AttackEffect(*this, 5);
            }
            if (EnteredFrame(*this, 3)) {
                if (charging) {
                    ChargeFlash(*this, 20, 50);
                    return;
                }
                speed.x = 2;
                PlayCommonSound(29);
            }
            if (frame >= 5) {
                BrakeSlide(*this, 0.15f);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                speed.x = 2;
                PlayCommonSound(29);
            }
            if (EnteredFrame(*this, 1)) {
                AttackEffect(*this, 5);
            }
            if (frame >= 3) {
                BrakeSlide(*this, 0.15f);
            }
        }
        return;
    case 305:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        BrakeForward(*this, 0.2f);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 1)) {
            float args[3] = { 0, 0, 10 };
            Spawn(848, position.x - direction * 40, position.y + 120, direction, 1, args, 3);
        }
        if (EnteredFrame(*this, 2)) {
            PlayCommonSound(28);
        }
        return;
    case 306:
        if (!AirAttack(*this) || sequence) {
            return;
        }
        if (EnteredFrame(*this, 2)) {
            PlayCommonSound(28);
        }
        if (EnteredFrame(*this, 2)) {
            AttackEffect(*this, 6);
        }
        return;
    case 307:
        HoldAttack(*this);
        speed.x -= 0.5f;
        if (speed.x < 2) {
            speed.x = 2;
        }
        if (!AirAttack(*this) || sequence) {
            return;
        }
        if (EnteredFrame(*this, 1)) {
            speed.x = 12.5f;
            speed.y = 10;
            gravity.y = 0.5f;
        }
        if (EnteredFrame(*this, 2)) {
            AttackEffect(*this, 7);
        }
        if (EnteredFrame(*this, 3)) {
            PlayCharacterSound(0);
        }
        if (EnteredFrame(*this, 8)) {
            gravity.y = 0.6f;
        }
        return;
    case 308:
        HoldAttack(*this);
        speed.y -= gravity.y;
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceOrFall(*this);
        if (sequence) {
            return;
        }
        if (EnteredFrame(*this, 4)) {
            AttackEffect(*this, 8);
        }
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(29);
        }
        if (EnteredFrame(*this, 6)) {
            collision = kNoContact;
        }
        if (EnteredFrame(*this, 7)) {
            collision = kNoContact;
        }
        if (EnteredFrame(*this, 8)) {
            collision = kNoContact;
        }
        return;
    case 309:
        speed.y -= gravity.y;
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceOrFall(*this);
        if (sequence) {
            return;
        }
        if (EnteredFrame(*this, 2)) {
            speed.x *= 0.5f;
            speed.y = 5;
            gravity.y = 0.5f;
            PlayCommonSound(29);
        }
        if (EnteredFrame(*this, 7)) {
            gravity.y = 0.5f;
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
        SlidingStrike(*this);
        return;
    case 321:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame > 3) {
            BrakeForward(*this, 0.3f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 2)) {
            speed.x = 4.5f;
        }
        if (EnteredFrame(*this, 3)) {
            PlayCharacterSound(0);
            preserve_speed = false;
            AttackEffect(*this, 12);
        }
        return;
    case 322:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame >= 4) {
            BrakeForward(*this, 0.2f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            speed.x = 4;
        }
        if (EnteredFrame(*this, 4)) {
            PlayCharacterSound(0);
        }
        return;

    // The first group is delayed until the counter next reaches 1 modulo 10.
    case 400: {
        CheckLedge();
        if (sequence < 2 && !input.buttons[1]) {
            charging = false;
        }
        if (action_data[0] > 0) {
            ++action_data[0];
            if (!sequence) {
                if (action_data[0] % 10 == 1 && action_data[1] < 3) {
                    ButterflyFan(*this, 3, true);
                }
            } else {
                if (action_data[0] % 10 == 1 && action_data[1] < 4) {
                    ButterflyFan(*this, 2, true);
                }
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 5) && charging) {
                CreateEffect(62, position.x, position.y + 150,
                             direction, 1);
                NextSequence();
            }
            if (EnteredFrame(*this, 6)) {
                AimFan(*this);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 2)) {
            AimFan(*this, sequence);
        }
        return;
    }
    case 401: {
        CheckLedge();
        if (sequence < 2 && !input.buttons[1]) {
            charging = false;
        }
        if (action_data[0] > 0) {
            // Sharing this loop counter between the two spreads preserves
            // VC8's choice of multiplication operands in both branches.
            int i;
            ++action_data[0];
            if (!sequence) {
                if (action_data[0] % 10 == 1 && action_data[1] < 3) {
                    ButterflyFan(*this, 3, false, i);
                }
            } else {
                if (action_data[0] % 10 == 1 && action_data[1] < 3) {
                    ButterflyFan(*this, 2, false, i);
                }
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 5) && charging) {
                CreateEffect(62, position.x, position.y + 150,
                             direction, 1);
                NextSequence();
            }
            if (EnteredFrame(*this, 6)) {
                AimFan(*this);
            }
        }
        if (sequence != 1 || !EnteredFrame(*this, 2)) {
            return;
        }
        AimFan(*this);
        return;
    }
    case 402:
        if (frame <= 1 || frame >= 7) {
            CheckLedge();
        }
        if (!input.buttons[1]) {
            charging = false;
        }
        if (speed.x < 0) {
            speed.x += 0.75f;
            if (speed.x > 0) {
                speed.x = 0;
            }
        }
        if (action_data[0] == 1) {
            if (action_data[1] % 3 == 0 && action_data[2] < 4) {
                RisingButterflies(*this);
            }
            ++action_data[1];
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 2)) {
            speed.x = -15;
        }
        if (EnteredFrame(*this, 3)) {
            collision = kHitContact;
            SpendSpirit(200, 45);
            GainCardGauge(50);
            action_data[0] = 1;
            PlayCharacterSound(1);
        }
        return;
    case 404:
        FanAttack(*this);
        return;
    case 406: {
        if (CheckShotLanding(*this)) {
            return;
        }
        if (action_data[0] > 0) {
            ++action_data[0];
            if (!sequence) {
                if (action_data[0] % 10 == 1 && action_data[1] < 3) {
                    ButterflyFan(*this, 3, true);
                }
            } else {
                if (action_data[0] % 10 == 1 && action_data[1] < 4) {
                    ButterflyFan(*this, 2, true);
                }
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1) || EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 5) && charging) {
                CreateEffect(62, position.x, position.y + 150,
                             direction, 1);
                NextSequence();
            }
            if (EnteredFrame(*this, 6)) {
                AimFan(*this);
            }
            if (EnteredFrame(*this, 14)) {
                gravity.y = 0.6f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 2)) {
                AimFan(*this);
            }
            if (EnteredFrame(*this, 12)) {
                gravity.y = 0.6f;
            }
        }
        return;
    }
    case 408:
        CheckLedge();
        BrakeForward(*this, 0.5f);
        HoldAttack(*this);
        if (Advance()) {
            SetAction(kIdle);
            preserve_speed = false;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                AttackEffect(*this, 4);
                preserve_speed = false;
            }
            if (EnteredFrame(*this, 4)) {
                PlayCharacterSound(0);
            }
            if (frame >= 6) {
                BrakeForward(*this, 1);
            }
        }
        return;
    case 409:
        speed.y -= gravity.y;
        if (position.y + speed.y <= GroundHeight() && speed.y < 0) {
            SetAction(kLand);
            Stop();
            position.y = GroundHeight();
            return;
        }
        AdvanceOrFall(*this);
        return;
    // Ground arcs use sequence 1 for the longer, faster charged volley.
    case 410: {
        CheckLedge();
        HoldHeavy(*this);
        if (!sequence && action_data[0] == 1) {
            EmitArc(*this, 5, 5, false);
        }
        if (sequence == 1 && action_data[0] == 1) {
            EmitArc(*this, 3, 9, false);
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 5) && charging) {
                CreateEffect(62, position.x, position.y + 155,
                             direction, 1);
                NextSequence();
            }
            if (EnteredFrame(*this, 7)) {
                StartArc(*this, false);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 3)) {
                StartArc(*this, false);
            }
        }
        return;
    }
    case 411:
        HeavyShot(*this, false);
        return;
    case 412:
        if (!sequence || sequence == 5) {
            CheckLedge();
        }
        if (sequence >= 1 && sequence <= 4) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(5);
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            speed.y = 10;
            gravity.y = 0.3f;
        }
        if (EnteredSequence(*this, 2)) {
            EmitCircle(*this);
        }
        if (EnteredSequence(*this, 3)) {
            gravity.y = 0.3f;
        }
        return;
    case 414: {
        if (sequence == 2) {
            CheckLedge();
        }
        if (LandHeavy(*this)) {
            return;
        }
        HoldHeavy(*this);
        if (!sequence && action_data[0] == 1) {
            EmitArc(*this, 5, 5, false);
        }
        if (sequence == 1 && action_data[0] == 1) {
            EmitArc(*this, 3, 9, false);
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
            if (EnteredFrame(*this, 5) && charging) {
                CreateEffect(62, position.x, position.y + 155,
                             direction, 1);
                NextSequence();
            }
            if (EnteredFrame(*this, 7)) {
                StartArc(*this, false);
            }
            if (EnteredFrame(*this, 15)) {
                gravity.y = 0.5f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 3)) {
                StartArc(*this, false);
            }
            if (EnteredFrame(*this, 13)) {
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 415:
        HeavyShot(*this, true);
        return;
    case 416: {
        if (sequence == 2) {
            CheckLedge();
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            SetSequence(2);
            gravity.y = 0;
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        HoldHeavy(*this);
        if (!sequence && action_data[0] == 1) {
            EmitArc(*this, 5, 5, true);
        }
        if (sequence == 1 && action_data[0] == 1) {
            EmitArc(*this, 3, 9, true);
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
            if (EnteredFrame(*this, 5) && charging) {
                CreateEffect(62, position.x, position.y + 155,
                             direction, 1);
                NextSequence();
            }
            if (EnteredFrame(*this, 7)) {
                StartArc(*this, true);
            }
            if (EnteredFrame(*this, 15)) {
                gravity.y = 0.5f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 3)) {
                StartArc(*this, true);
            }
            if (EnteredFrame(*this, 13)) {
                gravity.y = 0.5f;
            }
        }
        return;
    }
    case 418:
        if (sequence == 1 || (!sequence && frame >= 3)) {
            speed.y -= gravity.y;
            BrakeForward(*this, 0.5f);
            if (IsLanding()) {
                SetSequence(2);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        if ((!sequence && frame <= 2) || sequence == 2) {
            CheckLedge();
        }
        AdvanceOrFall(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 3)) {
                speed.x = 15;
                speed.y = 10;
                gravity.y = 0.5f;
            }
            if (EnteredFrame(*this, 3)) {
                PlayCharacterSound(0);
            }
            if (EnteredFrame(*this, 4)) {
                AttackEffect(*this, 7);
            }
        }
        return;

    // The four versions distinguish elevation and whether the cast starts in midair.
    case 500:
        ButterflySkill(*this);
        return;
    case 501: {
        CheckLedge();
        skill_index = 0;
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                SpawnButterflies(*this, true, false);
            }
        }
        return;
    }
    case 502: {
        if (sequence == 2) {
            CheckLedge();
        }
        skill_index = 0;
        if (sequence < 2) {
            speed.y -= gravity.y;
        }
        if ((!sequence && frame >= 11 && IsLanding()) ||
            (sequence == 1 && frame >= 11 && IsLanding())) {
            SetSequence(2);
            Stop();
            position.y = GroundHeight();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1) || EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                SpawnButterflies(*this, false, true);
            }
            if (EnteredFrame(*this, 11)) {
                gravity.y = 0.4f;
            }
        }
        return;
    }
    case 503: {
        if (sequence == 2) {
            CheckLedge();
        }
        skill_index = 0;
        if (sequence < 2) {
            speed.y -= gravity.y;
        }
        if ((!sequence && frame >= 11 && IsLanding()) ||
            (sequence == 1 && frame >= 11 && IsLanding())) {
            SetSequence(2);
            Stop();
            position.y = GroundHeight();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1) || EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                SpawnButterflies(*this, true, true);
            }
            if (EnteredFrame(*this, 11)) {
                gravity.y = 0.4f;
            }
        }
        return;
    }
    case 505: {
        CheckLedge();
        skill_index = 4;
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                SpawnFan(*this, false);
            }
        }
        return;
    }
    case 506: {
        CheckLedge();
        skill_index = 4;
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                SpawnFan(*this, true);
            }
        }
        return;
    }
    case 507: {
        if (sequence == 2) {
            CheckLedge();
        }
        skill_index = 4;
        if (sequence < 2) {
            speed.y -= gravity.y;
        }
        if (!sequence && frame >= 11 && IsLanding()) {
            SetSequence(2);
            Stop();
            position.y = GroundHeight();
            return;
        }
        if (sequence == 1 && frame >= 11 && IsLanding()) {
            SetSequence(2);
            Stop();
            position.y = GroundHeight();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1) || EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                SpawnFan(*this, false);
            }
            if (EnteredFrame(*this, 11)) {
                gravity.y = 0.4f;
            }
        }
        return;
    }
    case 508: {
        if (sequence == 2) {
            CheckLedge();
        }
        skill_index = 4;
        if (sequence < 2) {
            speed.y -= gravity.y;
        }
        if ((!sequence && frame >= 11 && IsLanding()) ||
            (sequence == 1 && frame >= 11 && IsLanding())) {
            SetSequence(2);
            Stop();
            position.y = GroundHeight();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1) || EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                SpawnFan(*this, true);
            }
            if (EnteredFrame(*this, 11)) {
                gravity.y = 0.4f;
            }
        }
        return;
    }
    case 510:
        ForwardSpiral(*this, false);
        return;
    case 511:
        RetreatSpiral(*this);
        return;
    case 512:
        ForwardSpiral(*this, true);
        return;
    case 513: {
        speed.y -= gravity.y;
        speed.x += 0.25f;
        if (speed.x > -2) {
            speed.x = -2;
        }
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(Character::kLand);
            return;
        }
        skill_index = 8;
        if (sequence == 1) {
            TrailSpiral(*this, true, true);
        }
        if (Advance()) {
            SetAction(Character::kFalling);
        }
        if (EnteredSequence(*this, 1)) {
            UseSkill(*this, 10);
            action_data[0] = 1;
            speed.x = -15;
            speed.y = 7.5f;
            gravity.y = 0.35f;
        }
        return;
    }
    case 520:
        SpiritWave(*this, 5);
        return;
    case 521:
        SpiritWave(*this, 8);
        return;
    case 522: {
        if (sequence == 2) {
            CheckLedge();
        }
        skill_index = 1;
        if (sequence <= 1) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1) || EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                collision = AttackObject::kHitContact;
                float args[3] = { 0, 0, 0 };
                Spawn(815, position.x + direction * 95,
                      position.y + 150, direction, 1, args, 3);
                args[2] = 1;
                if (skill_levels[1] >= 1) {
                    args[2] = 2;
                }
                if (skill_levels[1] >= 3) {
                    args[2] = 3;
                }
                for (int i = 0; i < 5 * 5; i += 5) {
                    args[0] = static_cast<float>(i) - 5 * 2;
                    Spawn(815, position.x + direction * 95,
                          position.y + 150, direction, 1, args, 3);
                }
                PlayCharacterSound(12);
                GainCardGauge(50);
                SpendSpirit(200, 120);
            }
            if (EnteredFrame(*this, 17)) {
                gravity.y = 0.4f;
            }
        }
        return;
    }
    case 523: {
        if (sequence == 2) {
            CheckLedge();
        }
        skill_index = 1;
        if (sequence <= 1) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1) || EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                collision = AttackObject::kHitContact;
                float args[3] = { 0, 0, 0 };
                Spawn(815, position.x + direction * 95,
                      position.y + 150, direction, 1, args, 3);
                args[2] = 1;
                if (skill_levels[1] >= 1) {
                    args[2] = 2;
                }
                if (skill_levels[1] >= 3) {
                    args[2] = 3;
                }
                for (int i = 0; i < 8 * 5; i += 8) {
                    args[0] = static_cast<float>(i) - 8 * 2;
                    Spawn(815, position.x + direction * 95,
                          position.y + 150, direction, 1, args, 3);
                }
                PlayCharacterSound(12);
                GainCardGauge(50);
                SpendSpirit(200, 120);
            }
            if (EnteredFrame(*this, 17)) {
                gravity.y = 0.4f;
            }
        }
        return;
    }
    case 525:
        SpiritColumn(*this);
        return;
    case 526: {
        CheckLedge();
        skill_index = 5;
        if (Advance()) {
            SetAction(kIdle);
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (!sequence && EnteredFrame(*this, 6)) {
            collision = AttackObject::kHitContact;
            float args[3] = { 0, 20, 12 };
            Spawn(816, position.x + direction * 95,
                  position.y + 140, direction, 1, args, 3);
            args[2] = 1;
            PlayCharacterSound(16);
            GainCardGauge(50);
            SpendSpirit(200, 120);
        }
        return;
    }
    case 530:
        DelayedSpirits(*this, 3);
        return;
    case 531:
        DelayedSpirits(*this, 4);
        return;
    case 540:
        SpiritRing(*this, 4);
        return;
    case 541:
        SpiritRing(*this, 0);
        return;
    case 542: {
        if (sequence == 4) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(4);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        skill_index = 2;
        HoldLight(*this);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 4)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 3)) {
            gravity.y = 0.5f;
        }
        if (EnteredSequence(*this, 1)) {
            UseSkill(*this, 13);
            collision = AttackObject::kHitContact;
            for (int i = 0; i < 6; ++i) {
                float args[3] = { static_cast<float>(i * 60), 300, 4 };
                // The vertical offset uses the slot minus six.
                Spawn(820, position.x + (Cos(i * 60.0f) * 300 + 50) * direction,
                      position.y + 170 + Sin(i - 6.0f) * 300,
                      direction, 1, args, 3);
            }
        }
        return;
    }
    case 543: {
        if (sequence == 4) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(4);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        skill_index = 2;
        HoldLight(*this);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 4)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 3)) {
            gravity.y = 0.5f;
        }
        if (EnteredSequence(*this, 1)) {
            UseSkill(*this, 13);
            collision = AttackObject::kHitContact;
            for (int i = 0; i < 6; ++i) {
                float args[3] = { static_cast<float>(i * 60), 300, 0 };
                // The vertical offset uses the slot minus six.
                Spawn(820, position.x + (Cos(i * 60.0f) * 300 + 50) * direction,
                      position.y + 170 + Sin(i - 6.0f) * 300,
                      direction, 1, args, 3);
            }
        }
        return;
    }
    case 545:
        HoldSpirit(*this, false);
        return;
    case 546:
        HoldSpirit(*this, true);
        return;
    // Both captures pin the opponent to an offset from the current animation frame.
    case 550:
        CaptureAttack(*this);
        return;
    case 551: {
        if (!sequence || sequence == 6) {
            CheckLedge();
        }
        if (sequence == 1 &&
            (collision == AttackObject::kHitContact ||
             collision == AttackObject::kArmoredHit)) {
            Capture(*this, true);
            return;
        }
        if (sequence == 2 || sequence == 4 || sequence == 5) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                SetSequence(6);
                Stop();
                return;
            }
        }
        if (sequence == 3) {
            opponent->clamp_horizontal = false;
            action_values[0] -= 0.5f;
            if (action_values[0] < 0) {
                action_values[0] = 0;
            }
            SetVelocity(-45, action_values[0]);
            AttachOpponent(*this);
            if (sequence_time >= 60) {
                NextSequence();
                opponent->SetAction(101);
                AttachOpponent(*this);
                return;
            }
        }
        skill_index = 10;
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            PlayCharacterSound(20);
            GainCardGauge(50);
            SpendSpirit(200, 120);
            action_values[0] = 15.0f;
            SetVelocity(-45, action_values[0]);
            gravity.y = 0.4f;
            float args[3] = { 0, 0, 2 };
            Spawn(822, position.x + direction * 51,
                  position.y - 157, direction, -1, args, 3);
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(Character::kFalling);
            return;
        }
        if (sequence == 1) {
            if (sequence_time >= 30) {
                speed.x *= 0.75f;
                speed.y *= 0.8f;
                NextSequence();
                return;
            }
            if (opponent->position.y > opponent->GroundHeight()) {
                collision_limit = 1;
            } else {
                collision_limit = 0;
            }
        }
        if (sequence == 4) {
            if (!frame) {
                opponent->clamp_horizontal = false;
                AttachOpponent(*this);
            }
            if (EnteredFrame(*this, 1)) {
                ReleaseOpponent(*this, true);
            }
        }
        return;
    }
    case 560:
        ButterflyDash(*this);
        return;
    case 561: {
        CheckLedge();
        skill_index = 3;
        HoldLight(*this);
        if (sequence == 1) {
            int minimum;
            speed.x -= 0.5f;
            if (speed.x < 11) {
                speed.x = 11.0f;
            }
            minimum = 8;
            if (skill_levels[3] >= 1) {
                minimum = 4;
            }
            if (sequence_time >= 40 ||
                ((opponent->position.x - position.x) * direction <= 120 &&
                 sequence_time >= minimum)) {
                NextSequence();
                if (skill_levels[3] >= 3) {
                    SetSequence(3);
                }
                return;
            }
            if (!(sequence_time % 2)) {
                DashButterfly(*this);
            }
        }
        if (sequence == 2) {
            StopDash(*this, 4);
        }
        if (sequence == 3) {
            StopDash(*this, 2);
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 3)) {
            SetAction(Character::kIdle);
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = 15;
            PlayCharacterSound(14);
            SpendSpirit(200, 120);
            GainCardGauge(50);
            SkillFlash(*this, -1);
        }
        if ((sequence == 2 || sequence == 3) && EnteredFrame(*this, 2)) {
            PlayCharacterSound(11);
        }
        if (sequence == 3 && EnteredFrame(*this, 2)) {
            Scatter(*this);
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
        if (sequence < 2) {
            HoldHeavy(*this);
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
                if (action_data[4] == 1) {
                    SpiritScatter(*this);
                } else {
                    SpiritScatter(*this);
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
                CreateEffect(62, position.x - direction * 23,
                             position.y + 107, direction, 1);
            }
            float args[3] = { 0, 0, 4 };
            Spawn(808, position.x - direction * 23,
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
    }
    case 565:
        PetalWheel(*this);
        return;
    case 566:
        PetalWheel(*this);
        return;
    case 567: {
        if (sequence == 2) {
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
        skill_index = 7;
        speed.x += 0.5f;
        if (speed.x > 0) {
            speed.x = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 2)) {
                speed.x = -20;
                speed.y = 10;
                gravity.y = 0.35f;
                PlayCharacterSound(17);
                SpendSpirit(200, 120);
                GainCardGauge(50);
                SpawnPetal(*this, 80, 40, true);
            }
            if (EnteredFrame(*this, 3)) {
                SpawnPetal(*this, 95, 230, true);
            }
            if (EnteredFrame(*this, 4)) {
                SpawnPetal(*this, 20, 290, true);
            }
            if (EnteredFrame(*this, 5)) {
                SpawnPetal(*this, -80, 250, true);
            }
            if (EnteredFrame(*this, 6)) {
                SpawnPetal(*this, -110, 160, true);
            }
        }
        if (sequence == 1 && sequence_time >= 50) {
            SetAction(Character::kFalling);
        }
        return;
    }
    case 570:
        Veil(*this);
        return;
    case 571: {
        CheckLedge();
        skill_index = 11;
        HoldLight(*this);
        if (speed.x > 0) {
            BrakeForward(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 2)) {
            if (skill_levels[11] >= 4) {
                SetSequence(4);
                return;
            }
            if (skill_levels[11] >= 2) {
                SetSequence(3);
                return;
            }
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(Character::kIdle);
        }
        if (EnteredSequence(*this, 4)) {
            SetAction(Character::kIdle);
        }
        if ((sequence == 2 || sequence == 3 || sequence == 4) &&
            EnteredFrame(*this, 1)) {
            StartVeil(*this, true);
        }
        return;
    }
    case 599:
        if (action_data[0] > 0 && frame < 7 && action_data[0] < 12) {
            action_data[2] = static_cast<short>(RandomU32() % 35);
            float args[3];
            args[0] = static_cast<float>(-20 - action_data[2]);
            args[1] = static_cast<float>(static_cast<short>(RandomU32() % 5 + 10));
            args[2] = 0;
            Spawn(807, position.x + (action_data[0] + 1) * direction * 20,
                  position.y, direction, 1, args, 3);
            args[0] = static_cast<float>(RandomU32() % 360);
            args[1] = 0;
            args[2] = 1;
            Spawn(801, position.x + (action_data[0] + 1) * direction * 20,
                  position.y, direction, 1, args, 3);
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

    case 600:
        CheckLedge();
        SetSpellBackground(2, 2);
        if (sequence == 2 && sequence_time >= 72) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 2)) {
            sequence_time = 0;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 2)) {
                CastSpell(*this, 0, 125);
            }
            if (EnteredFrame(*this, 4)) {
                PetalCircle(*this, 850, false);
            }
        }
        return;
    case 601:
        SideSpell(*this, false);
        return;
    case 651: {
        if (sequence == 4) {
            CheckLedge();
        }
        if (sequence <= 2) {
            SetSpellBackground(2, 2);
        }
        if (sequence == 2 || sequence == 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(4);
                return;
            }
        }
        if (sequence == 1 && sequence_time >= 63) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            float args[3] = { 0, 0, 4 };
            Spawn(851, position.x + direction * 105,
                  position.y + 146, direction, 1, args, 3);
            PlayCharacterSound(51);
        }
        if (!sequence) {
            if (EnteredFrame(*this, 2)) {
                action_values[0] = speed.x;
                action_values[1] = speed.y;
                Stop();
                CastSpell(*this, -40, 150);
            }
            if (EnteredFrame(*this, 3)) {
                speed.x = action_values[0];
                speed.y = action_values[1];
            }
        }
        if (sequence == 2 && EnteredFrame(*this, 1)) {
            gravity.y = 0.2f;
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(Character::kFalling);
        }
        return;
    }
    case 602:
        ForwardSpell(*this, 852);
        return;
    case 603:
        CheckLedge();
        SetSpellBackground(2, 2);
        if (sequence == 2 && action_data[1] >= 120) {
            NextSequence();
            return;
        }
        if (action_data[0] == 1) {
            if (!(action_data[1] % 30) && action_values[1] < 6) {
                PetalCircle(*this, 853, true);
                action_values[1] += 5;
            }
            ++action_data[1];
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 2)) {
            sequence_time = 0;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 2)) {
                CastSpell(*this, 0, 125);
            }
            if (EnteredFrame(*this, 4)) {
                action_data[0] = 1;
            }
        }
        return;
    case 604:
        CheckLedge();
        SetSpellBackground(2, 2);
        if (sequence == 1 && sequence_time >= 24) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            float args[3] = { 0, 0, 4 };
            Spawn(854, opponent->position.x, 0, direction, 1, args, 3);
            PlayCharacterSound(54);
        }
        if (!sequence && EnteredFrame(*this, 1)) {
            CastSpell(*this, 10, 130);
        }
        return;
    case 605:
        ForwardSpell(*this, 855);
        return;
    case 606:
        CircleSpell(*this, false);
        return;
    case 656: {
        if (sequence <= 3) {
            SetSpellBackground(2, 2);
        }
        if (sequence == 5) {
            CheckLedge();
        }
        if (sequence == 2 && sequence_time >= 40) {
            gravity.y = 0.5f;
            NextSequence();
            return;
        }
        if ((sequence == 3 || sequence == 4) &&
            LandSpell(*this, 5, true)) {
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 2)) {
            sequence_time = 0;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 2)) {
                CastSpell(*this, 0, 125);
            }
            if (EnteredFrame(*this, 4)) {
                for (float i = 0; i < 12; ++i) {
                    float args[3] = { i * 30, 4, 12 };
                    Spawn(856, position.x + Cos(-args[0]) * 100 * direction,
                          position.y + Sin(-args[0]) * 100 + 100,
                          direction, 1, args, 3);
                }
                PlayCharacterSound(10);
            }
        }
        return;
    }
    case 607:
        PairedSpell(*this, false);
        return;
    case 657: {
        if (sequence == 5) {
            CheckLedge();
        }
        if (sequence <= 2) {
            SetSpellBackground(2, 2);
        }
        if ((sequence == 3 || sequence == 4) &&
            LandSpell(*this, 5, false)) {
            return;
        }
        if (sequence == 1) {
            if (!(sequence_time % 15) && action_data[0] <= 3) {
                SpawnPair(*this, true);
            }
            if (sequence_time >= 60) {
                NextSequence();
                return;
            }
        }
        if (sequence == 2 && sequence_time >= 0) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 2)) {
            sequence_time = 0;
        }
        if (!sequence && EnteredFrame(*this, 3)) {
            CastSpell(*this, -40, 153);
            float args[3] = { 0, 0, 14 };
            Spawn(857, position.x - direction * 20,
                  position.y, direction, -1, args, 3);
        }
        if (sequence == 3 && EnteredFrame(*this, 2)) {
            gravity.y = 0.25f;
        }
        return;
    }
    case 608:
        CheckLedge();
        SetSpellBackground(2, 2);
        if (sequence == 2 && sequence_time >= 32) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            PlayCharacterSound(13);
            collision = kHitContact;
            for (int angle = 0; angle < 360; angle += 40) {
                float args[3] = { static_cast<float>(angle), 600, 1 };
                Spawn(858, opponent->position.x, opponent->position.y + 100, direction, 1, args, 3);
            }
        }
        if (!sequence && EnteredFrame(*this, 4)) {
            CastSpell(*this, 0, 150);
        }
        return;
    case 609:
        CheckLedge();
        SetSpellBackground(2, 2);
        if (speed.x > 0) {
            BrakeForward(*this, 0.5f);
        }
        if (collision != kNoContact && collision_limit >= 1 && ++action_data[1] >= 2) {
            action_data[1] = 0;
            collision = kNoContact;
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 1)) {
            CastSpell(*this, 5, 100);
        }
        if (EnteredSequence(*this, 1)) {
            float args[3] = { 0, 0, 2 };
            Spawn(859, position.x, position.y, direction, -1, args, 3);
            PlayCharacterSound(58);
        }
        if (sequence == 1 && EnteredFrame(*this, 5)) {
            if (action_data[0] >= 4) {
                NextSequence();
                return;
            }
            ++action_data[0];
        }
        if (sequence == 2) {
            ++action_data[2];
            PlayCharacterSound(59);
            if (EnteredFrame(*this, 1)) {
                speed.x = 8;
                PlayCharacterSound(22);
                SkillFlash(*this, -1);
            }
            if (action_data[2] % 10 == 1 && action_data[2] <= 21) {
                float args[3] = { 0, 0, 0 };
                Spawn(859, position.x, position.y, direction, 1, args, 3);
            }
        }
        return;
    case 619:
        OrbitSpell(*this);
        return;
    case 695:
        SystemCard(*this, 6);
        return;
    case 696:
        CheckLedge();
        BrakeSlide(*this, 0.5f);
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                AttackEffect(*this, 4);
                speed.x = 10;
                preserve_speed = false;
            }
            if (EnteredFrame(*this, 5)) {
                PlayCharacterSound(0);
            }
            if (frame >= 6) {
                BrakeForward(*this, 1.2f);
            }
        }
        return;

    case 707:
        StoryRush(*this);
        return;
    case 708:
        StoryBackDash(*this);
        return;
    case 709: {
        if (!sequence) {
            speed.y -= gravity.y;
            if (position.y + speed.y <= GroundHeight() && speed.y < 0) {
                NextSequence();
                // This landing omits the usual sound 30.
                position.y = GroundHeight();
                speed.y = 0;
                return;
            }
        }
        if (sequence == 1) {
            speed.x -= 0.75f;
            if (speed.x <= 0) {
                speed.x = 0;
                if (++action_data[0] >= 2) {
                    NextSequence();
                    speed.x = -5;
                    speed.y = 5;
                }
            }
        }
        if (sequence == 2 || sequence == 3) {
            speed.y -= 0.25f;
            if (position.y + speed.y <= GroundHeight() && speed.y < 0) {
                Stop();
                position.y = GroundHeight();
                NextSequence();
                return;
            }
        }
        story::AdvanceStory(*this);
        return;
    }
    // Higher difficulties repeat the ring, shortening the hold after the last one.
    case 710: {
        if (sequence == 1) {
            float args[3];
            switch (g_Difficulty) {
            case 3:
                if (!sequence_time || sequence_time == 60 || sequence_time == 120) {
                    const float angle = static_cast<float>(RandomRange(360));
                    StoryRing(*this, args, angle, false);
                }
                if (sequence_time >= 180) {
                    NextSequence();
                    return;
                }
                break;
            case 2:
                if (!sequence_time || sequence_time == 60) {
                    const float angle = static_cast<float>(RandomRange(360));
                    StoryRing(*this, args, angle, false);
                }
                if (sequence_time >= 150) {
                    NextSequence();
                    return;
                }
                break;
            case 1:
                if (!sequence_time) {
                    const float angle = static_cast<float>(RandomRange(360));
                    StoryRing(*this, args, angle, true);
                }
                if (sequence_time >= 120) {
                    NextSequence();
                    return;
                }
                break;
            case 0:
                if (!sequence_time) {
                    const float angle = static_cast<float>(RandomRange(360));
                    StoryRing(*this, args, angle, true);
                }
                if (sequence_time >= 90) {
                    NextSequence();
                    return;
                }
                break;
            }
        }
        story::AdvanceStory(*this);
        if (EnteredSequence(*this, 1)) {
            float args[3] = { 0, 0, 4 };
            Spawn(900, position.x + direction * 50,
                  position.y + 170, direction, 1, args, 3);
            args[2] = 5;
            Spawn(900, position.x + direction * 50,
                  position.y + 170, direction, 1, args, 3);
        }
        return;
    }
    case 720: {
        if (!sequence && frame == 2 && speed.y > 0) {
            speed.y -= gravity.y;
            if (speed.y < 1) {
                speed.y = 1;
            }
        }
        if (sequence == 1) {
            float args[3];
            // The 210-tick cutoff belongs only to the four defined levels.
            switch (g_Difficulty) {
            case 3:
                StorySpiral(*this, args, 5, 10);
                if (sequence_time >= 210) {
                    NextSequence();
                    return;
                }
                break;
            case 2:
                StorySpiral(*this, args, 10, 12);
                if (sequence_time >= 210) {
                    NextSequence();
                    return;
                }
                break;
            case 1:
                StorySpiral(*this, args, 15, 15);
                if (sequence_time >= 210) {
                    NextSequence();
                    return;
                }
                break;
            case 0:
                StorySpiral(*this, args, 20, 20);
                if (sequence_time >= 210) {
                    NextSequence();
                    return;
                }
                break;
            }
        }
        if (sequence == 2 || sequence == 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(4);
                Stop();
                position.y = GroundHeight();
                return;
            }
        }
        story::AdvanceStory(*this);
        if (EnteredSequence(*this, 1)) {
            Stop();
        }
        if (EnteredSequence(*this, 3)) {
            if (position.y <= GroundHeight()) {
                SetAction(Character::kStoryIdle);
            } else {
                gravity.y = 0.2f;
            }
        }
        if (!sequence && EnteredFrame(*this, 2)) {
            speed.y = RandomRange(13) + 2.0f;
            gravity.y = 0.25f;
        }
        return;
    }
    // The forward step may advance twice. Only the transition into sequence 4 stops it.
    case 725:
        FadeStep(*this, true);
        if (EnteredSequence(*this, 4)) {
            return;
        }
        // Fall through.
    case 726:
        FadeStep(*this, false);
        return;
    case 730:
        if (sequence >= 1) {
            speed.y -= gravity.y;
            if (++action_data[0] >= 60) {
                Stop();
                SetAction(731);
                return;
            }
        }
        story::AdvanceStory(*this);
        if (EnteredSequence(*this, 1)) {
            direction = -1;
            speed.x = (640 - position.x) / 60 * -1;
            speed.y = 18.5f;
            gravity.y = 0.5f;
        }
        return;
    case 731:
        StoryCard(*this);
        return;
    case 770:
        story::ShowCard(*this);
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
        StoryEntrance(*this);
        return;
    case 798: {
        if (sequence <= 1) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                PlayCommonSound(30);
                position.y = GroundHeight();
                speed.y = 0;
                return;
            }
        }
        if (sequence == 2) {
            speed.x -= 0.75f;
            if (speed.x < 0) {
                speed.x = 0;
                position.x = 800;
            }
            if (position.x < 800) {
                position.x = 800;
            }
        }
        if (Advance()) {
            SetAction(Character::kStoryIdle);
        }
        return;
    }

    default:
        UpdateCommonAction();
        return;
    }
    Advance();
}
