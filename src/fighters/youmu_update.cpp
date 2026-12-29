#include "fighters/youmu.h"

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/flight_update.h"
#include "fighters/story_input.h"
#include "fighters/youmu_skills.h"
#include "fighters/youmu_spells.h"

namespace {

using namespace action_update;

// The companion's delayed pose can outlive its activating animation. Spell startup,
// a knockout or expiry of the countdown ends the effect.
__forceinline void UpdateCompanionTimers(Youmu& fighter) {
    if (fighter.companion_delay >= 1) {
        --fighter.companion_delay;
    }
    if (fighter.echo_time > 0) {
        if (fighter.suppress_card_gain > 0) {
            fighter.card_gain_scale = 0;
        }
        --fighter.echo_time;
        if (fighter.hp <= 0 || fighter.opponent->hp <= 0) {
            fighter.echo_time = 0;
        }
        if (fighter.action >= 600 && fighter.action <= 699) {
            if (fighter.action == 602 || fighter.action == 605) {
                if (fighter.sequence == 0) {
                    fighter.echo_time = 0;
                }
            } else {
                fighter.echo_time = 0;
            }
        }
    } else {
        fighter.suppress_card_gain = 0;
    }
}

// The two charged attacks share the same arc object. Its third parameter
// selects the pattern and is independent of the charge level.
__forceinline void SpawnArc(Youmu& fighter, float pattern) {
    float parameters[] = {0, 0, pattern};
    fighter.Spawn(848, fighter.position.x, fighter.position.y, fighter.direction, 1,
                  parameters, 3);
}

__forceinline void ChargedSlash(Youmu& fighter, bool low) {
    if (InterruptGroundAttack(fighter, true)) {
        return;
    }
    if (!fighter.input.buttons[0]) {
        fighter.charging = 0;
    }
    if (fighter.preserve_speed) {
        BrakeSlide(fighter, 0.5f);
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }

    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, low ? 5 : 4)) {
            if (fighter.charging == 1) {
                fighter.NextSequence();
                if (low) {
                    fighter.CreateEffect(62, fighter.position.x - 95 * fighter.direction,
                                         fighter.position.y + 118, fighter.direction, 1);
                } else {
                    fighter.CreateEffect(62, fighter.position.x + 70 * fighter.direction,
                                         fighter.position.y + 106, fighter.direction, 1);
                }
            } else {
                fighter.speed.x = low ? 10.0f : 20.0f;
                fighter.preserve_speed = false;
            }
        }
        if (EnteredFrame(fighter, low ? 6 : 5)) {
            fighter.PlayCommonSound(29);
            SpawnArc(fighter, low ? 1.0f : 0.0f);
        }
        if (fighter.frame >= 5) {
            BrakeForward(fighter, 2);
        }
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, low ? 1 : 2)) {
            fighter.speed.x = low ? 15.0f : 30.0f;
            fighter.preserve_speed = false;
            fighter.PlayCommonSound(29);
            if (!low) {
                SpawnArc(fighter, 0);
            }
        }
        if (low && EnteredFrame(fighter, 2)) {
            SpawnArc(fighter, 1);
        }
        if (fighter.frame >= 2) {
            BrakeForward(fighter, 2);
        }
    }
}

__forceinline void RenewContact(Youmu& fighter) {
    if (fighter.collision != AttackObject::kNoContact && ++fighter.action_data[0] > 5) {
        fighter.collision = AttackObject::kNoContact;
        fighter.action_data[0] = 0;
    }
}

__forceinline void RunningSlash(Youmu& fighter, short dash_frame, short sound_frame) {
    if (InterruptGroundAttack(fighter, true)) {
        return;
    }
    if (fighter.frame > dash_frame) {
        BrakeForward(fighter, 3);
    }
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, dash_frame)) {
        fighter.speed.x = 15;
    }
    if (EnteredFrame(fighter, sound_frame)) {
        fighter.PlayCommonSound(29);
        fighter.preserve_speed = false;
    }
}

// Each fan starts at an offset measured along the current facing direction.
// Negative offsets put the origin behind the fighter.
__forceinline void FireFan(Youmu& fighter, int offset, int height, float angle, float speed,
                           float spread) {
    fighter.SpendSpirit(200, 45);
    fighter.GainCardGauge(50);
    float parameters[] = {angle, speed, 0, 5, spread};
    if (offset < 0) {
        fighter.Spawn(800, fighter.position.x - (-offset) * fighter.direction,
                      fighter.position.y + height, fighter.direction, 1, parameters, 5);
    } else {
        fighter.Spawn(800, fighter.position.x + offset * fighter.direction,
                      fighter.position.y + height, fighter.direction, 1, parameters, 5);
    }
}

__forceinline bool GroundFan(Youmu& fighter, short recovery, short frame) {
    fighter.CheckLedge();
    if (fighter.sequence < 2 && !fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    if (fighter.Advance()) {
        fighter.SetAction(recovery);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return false;
    }
    return EnteredFrame(fighter, frame);
}

__forceinline void AirFan(Youmu& fighter, float spread) {
    if (fighter.sequence == 1) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 0) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.NextSequence();
            fighter.air_moves = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 0 && EnteredFrame(fighter, 4)) {
        FireFan(fighter, -45, 225, 70, 30, spread);
    }
}

__forceinline void CommandCompanion(Youmu& fighter, short command) {
    fighter.GainCardGauge(50);
    fighter.companion_busy = true;
    fighter.companion_command = command;
    fighter.SpendSpirit(200, 60);
}

__forceinline void AirCommand(Youmu& fighter, short command, short landing, short fall) {
    if (fighter.sequence == landing) {
        fighter.CheckLedge();
    }
    if (fighter.sequence < landing) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(landing);
            fighter.air_moves = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    if (fighter.sequence < 2 && !fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (command == 2) {
        if (fighter.sequence == 0 && EnteredFrame(fighter, 4)) {
            CommandCompanion(fighter, command);
        }
    } else if (EnteredSequence(fighter, 1)) {
        CommandCompanion(fighter, command);
    }
    if (EnteredSequence(fighter, fall)) {
        fighter.gravity.y = 0.6f;
    }
    if (EnteredSequence(fighter, landing)) {
        fighter.SetAction(Character::kFalling);
    }
}

} // namespace

void Youmu::Update() {
    using namespace action_update;
    using namespace youmu_update;

    center_x = 0;
    center_y = 90;
    UpdateCompanionTimers(*this);
    if (hit_stop || opponent->time_stop) {
        return;
    }
    // Only idle, crouching, walking and falling share the final Advance.
    // Every other path handles its own animation or delegates it.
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
        Jump(*this, 0, 16, 0.8f);
        return;
    case kJumpForward:
        Jump(*this, 6.5f, 16, 0.8f);
        return;
    case kJumpBack:
        Jump(*this, -6.5f, 16, 0.8f);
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
        WakeupRoll(*this, 13.5f, 8, 0.5f);
        return;
    case 198:
        WakeupRoll(*this, -13.5f, 8, 0.5f);
        return;
    case kLastWakeup:
        CheckLedge();
        if (FinishWakeup(*this)) {
            return;
        }
        if (sequence == 0 && frame == 6 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        return;

    // Dashes and jump cancels
    case kDashForward:
        CheckLedge();
        preserve_speed = true;
        StartTrail(3, 4, 0xffff00);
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
            if ((direction * input.horizontal <= 0 && action_data[0] > 5) ||
                action_data[0] > 60) {
                SetAction(kDashStop);
                return;
            }
        }
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(15);
            DashBurst(*this, 30, 80);
        }
        return;
    case kDashBack:
        CheckLedge();
        speed.x += 1.75f;
        if (speed.x > 0) {
            speed.x = 0;
        }
        DashDust(*this, true);
        if (Advance()) {
            SetAction(kIdle);
            speed.x = 0;
            return;
        }
        if (EnteredFrame(*this, 1)) {
            SetHorizontalSpeed(-25);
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
        if (sequence == 0 && EnteredFrame(*this, 1)) {
            SetHorizontalSpeed(10);
            speed.y = 5;
            gravity.y = 0.5f;
            DashBurst(*this, 80, 110);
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
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-10);
            speed.y = 5;
            gravity.y = 0.5f;
            BackDashBurst(*this, 120);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;
    case kDashStop:
        CheckLedge();
        speed.x -= 0.75f;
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
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 0, 23, 0.75f);
        return;
    case kJumpCancelForward:
    case 212:
    case 221:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 11, 17.5f, 0.8f);
        return;
    case kJumpCancelBack:
    case kEscapeDownBack:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, -11, 17.5f, 0.8f);
        return;
    case 211:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 3, 23, 0.75f);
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
            flight_update::Steer(*this, 0.25f, 1);
            if (weather == kFreeGuardEscape) {
                SpendSpirit(6, 1);
            } else {
                SpendSpirit(12, 1);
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
        }
        return;
    case 217: // Flight aimed at the opponent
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
            flight_update::Steer(*this, 0.2f, 0.6f);
            action_values[0] += 0.3f;
            if (action_values[0] > 14.5f) {
                action_values[0] = 14.5f;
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
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 0, 23, 0.75f);
        return;
    case kEscapeForward:
        CheckLedge();
        preserve_speed = true;
        Advance();
        if (sequence == 1) {
            DashDust(*this, false);
            ++action_data[0];
            if ((direction * input.horizontal <= 0 && action_data[0] > 15) ||
                action_data[0] > 60) {
                SetAction(kDashStop);
                return;
            }
        }
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(7.5f);
            DashBurst(*this, 30, 80);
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
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-15);
            speed.y = 5;
            gravity.y = 0.75f;
            BackDashBurst(*this, 80);
        }
        return;
    case kEscapeAirForward:
        if (EndAirDash(*this)) {
            return;
        }
        if (sequence == 1 || sequence == 2) {
            DashDust(*this, false);
        }
        if (Advance()) {
            SetAction(kFalling);
        }
        if (sequence == 0 && EnteredFrame(*this, 1)) {
            action_data[0] = 0;
            SetHorizontalSpeed(10);
            speed.y = 5;
            gravity.y = 0.5f;
            DashBurst(*this, 80, 110);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;
    case kEscapeAirBack:
        if (EndAirDash(*this)) {
            return;
        }
        if (sequence < 3) {
            DashDust(*this, true);
        }
        if (Advance()) {
            SetAction(kFalling);
        }
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-10);
            speed.y = 5;
            gravity.y = 0.5f;
            BackDashBurst(*this, 120);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;

    // Ground attacks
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
            PlayCommonSound(28);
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
        if (frame >= 4) {
            BrakeForward(*this, 1.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            speed.x = 5;
        }
        if (EnteredFrame(*this, 3)) {
            speed.x = 10;
            PlayCommonSound(27);
            preserve_speed = false;
        }
        if (frame > 3) {
            BrakeForward(*this, 1);
        }
        return;
    case 302:
        ChargedSlash(*this, false);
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
        if (EnteredFrame(*this, 1)) {
            PlayCommonSound(28);
        }
        return;
    case 304:
        ChargedSlash(*this, true);
        return;
    case 305:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (EnteredSequence(*this, 0)) {
            speed.y = 0;
            speed.x = 12.5f;
            gravity.y = 0;
            preserve_speed = false;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 3)) {
                PlayCommonSound(28);
            }
            if (frame >= 4) {
                BrakeForward(*this, 0.5f);
            }
        }
        if (sequence == 1) {
            BrakeForward(*this, 0.5f);
            if (EnteredFrame(*this, 6)) {
                speed.x = 15;
                PlayCommonSound(27);
            }
        }
        return;

    // Air attacks
    case 306:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        if (Advance()) {
            SetAction(kFalling);
        }
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(27);
        }
        return;
    case 307:
        if (sequence == 1) {
            CheckLedge();
            BrakeForward(*this, 0.7f);
        }
        if (sequence == 0) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(1);
                position.y = GroundHeight();
                speed.y = 0;
                gravity.y = 0;
                speed.x *= 0.5f;
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
        }
        if (sequence == 0) {
            if (frame >= 3 && frame <= 5) {
                SetVelocity(15, action_values[0]);
                action_values[0] -= 2.5f;
                if (action_values[0] <= 2) {
                    action_values[0] = 2;
                }
            }
            if (EnteredFrame(*this, 3)) {
                PlayCommonSound(29);
                action_values[0] = 30;
            }
            if (EnteredFrame(*this, 6)) {
                gravity.y = 0.4f;
            }
        }
        return;
    case 308:
        if (sequence == 0) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Land(*this);
                return;
            }
        }
        if (sequence == 1 && IsLanding()) {
            SetSequence(2);
            if (collision != kNoContact) {
                NextFrame();
            }
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceOrIdle(*this);
        if (sequence == 0 && EnteredFrame(*this, 4)) {
            PlayCommonSound(29);
            speed.y = -40;
            speed.x = 0;
        }
        return;
    case 309:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        if (Advance()) {
            SetAction(kFalling);
        }
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(29);
            speed.y = 16;
            speed.x = 3;
            gravity.y = 0.75f;
        }
        if (sequence == 1 && sequence_time >= 15) {
            SetAction(kFalling);
        }
        return;
    case 310:
        if (EnteredSequence(*this, 0)) {
            speed.x = 0;
            speed.y = 0;
            gravity.y = 0.5f;
            action_data[0] = 0;
            collision_limit = 99;
            collision = kNoContact;
        }
        RenewContact(*this);
        if (sequence == 1) {
            if (sequence_time == 0) {
                speed.x = 17.5f;
            }
            if (sequence_time % 8 == 0) {
                PlayCommonSound(27);
            }
            // The active rush advances the contact timer twice per tick.
            RenewContact(*this);
            if (sequence_time > 30) {
                NextSequence();
                speed.y = 6;
                speed.x *= 0.5f;
            }
        }
        if (sequence == 2) {
            speed.y -= gravity.y;
            if (position.y + speed.y <= GroundHeight()) {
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
    case 311:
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
            PlayCommonSound(29);
            speed.x = 10;
        }
        if (frame >= 3) {
            BrakeForward(*this, 2);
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
    case 321:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame > 3) {
            BrakeForward(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(28);
            speed.x = 7.5f;
            preserve_speed = false;
        }
        return;
    case 322:
        RunningSlash(*this, 5, 6);
        return;
    case 323:
        RunningSlash(*this, 3, 2);
        return;

    // Ranged attacks
    case 400:
        if (GroundFan(*this, kIdle, 3)) {
            FireFan(*this, -80, 210, 35, 40, 0);
        }
        return;
    case 401:
        if (GroundFan(*this, kIdle, 4)) {
            FireFan(*this, -150, 25, -35, 40, 0);
        }
        return;
    case 402:
        if (GroundFan(*this, kCrouching, 4)) {
            FireFan(*this, 170, 25, -120, 30, -25);
        }
        return;
    case 404:
        AirFan(*this, 10);
        return;
    case 406:
        AirFan(*this, 60);
        return;
    case 408:
        CheckLedge();
        BrakeForward(*this, 0.75f);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            speed.x = 25.5f;
        }
        if (EnteredFrame(*this, 5)) {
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
    case 410:
        CheckLedge();
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            CommandCompanion(*this, 1);
        }
        return;
    case 411:
        CheckLedge();
        if (sequence == 1 && sequence_time >= 15) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (sequence == 0 && EnteredFrame(*this, 5)) {
            CommandCompanion(*this, 2);
        }
        return;
    case 412:
        CheckLedge();
        AdvanceOrIdle(*this);
        if (sequence == 0 && EnteredFrame(*this, 5)) {
            CommandCompanion(*this, 3);
        }
        return;
    case 414:
        AirCommand(*this, 1, 4, 3);
        return;
    case 415:
        AirCommand(*this, 2, 3, 2);
        return;
    case 416:
        AirCommand(*this, 3, 4, 3);
        return;
    case 418:
        CheckLedge();
        if (frame >= 8) {
            BrakeForward(*this, 1);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 6)) {
            PlayCommonSound(29);
        }
        return;

    // Skills
    case 500:
        Reflector(*this);
        return;
    case 501:
        Reflector(*this);
        return;
    case 505:
        CheckLedge();
        Wave(*this, 10, false);
        return;
    case 506:
        CheckLedge();
        Wave(*this, 17.5f, false);
        return;
    case 507:
        if (sequence == 1) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                SetSequence(1);
                return;
            }
        }
        Wave(*this, 10, true);
        return;
    case 508:
        if (sequence == 1) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                SetSequence(1);
                return;
            }
        }
        Wave(*this, 17.5f, true);
        return;
    case 510:
        SpreadShot(*this, 30, 60, 2);
        return;
    case 511:
        SpreadShot(*this, 60, 40, 4);
        return;
    case 520:
        PrepareRise(*this);
        if (sequence == 0 ||
            ((sequence == 1 || sequence == 4 || sequence == 5) && frame <= 1)) {
            if (skill_levels[1] >= 1) {
                strike_immunity = 2;
            }
        }
        if ((sequence == 1 || sequence == 2 || sequence == 4 || sequence == 5) &&
            LandRise(*this)) {
            return;
        }
        if (Advance()) {
            SetSequence(2);
            return;
        }
        if (sequence == 0 && EnteredFrame(*this, 3)) {
            RisingArc(*this, 0);
        }
        if (EnteredSequence(*this, 1)) {
            PayForSkill(*this);
            PlayCharacterSound(4);
            speed.x = 15;
            speed.y = 15;
            gravity.y = 0.75f;
            SkillFlash(*this, -1);
            if (skill_levels[1] >= 2) {
                SetSequence(4);
            }
            if (skill_levels[1] >= 4) {
                SetSequence(5);
            }
            return;
        }
        if (EnteredSequence(*this, 4)) {
            SetAction(kIdle);
            return;
        }
        if (EnteredSequence(*this, 5)) {
            SetSequence(2);
        }
        return;
    case 521:
        PrepareRise(*this);
        if (EnteredSequence(*this, 0)) {
            PayForSkill(*this);
            speed.x = 14.0f + skill_levels[1];
            CreateEffect(128, position.x + 200 * direction, position.y, direction, -1);
        }
        if (sequence == 0) {
            BrakeForward(*this, 0.75f);
        }
        if ((sequence == 1 || sequence == 2) && LandRise(*this)) {
            return;
        }
        AdvanceOrIdle(*this);
        if (sequence == 0) {
            if (EnteredFrame(*this, 3)) {
                PlayCharacterSound(4);
                RisingArc(*this, 1);
            }
            if (EnteredFrame(*this, 14)) {
                RisingArc(*this, 0);
            }
        }
        if (EnteredSequence(*this, 1)) {
            PlayCharacterSound(4);
            collision = kNoContact;
            collision_limit = 1;
            current_pose.collision_limit = 1;
            speed.x = 15;
            speed.y = 17.5f;
            gravity.y = 0.75f;
            SkillFlash(*this, -1);
        }
        return;
    case 525:
        ThrowOpponent(*this, false);
        return;
    case 526:
        ThrowOpponent(*this, true);
        return;
    case 529:
        if (sequence == 0 || sequence == 2) {
            CheckLedge();
        }
        if (speed.x > 0) {
            BrakeForward(*this, 1);
        }
        if (sequence == 1) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                speed.x *= 0.5f;
                speed.y = 0;
                NextSequence();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            speed.x = 25;
            speed.y = 8.5f;
            gravity.y = 0.85f;
            PlayCommonSound(29);
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredFrame(*this, 4)) {
            PlayCommonSound(28);
        }
        return;
    case 530:
    case 531:
        CheckLedge();
        skill_index = 9;
        if (sequence == 0) {
            if (EnteredFrame(*this, 2)) {
                SpendSpirit(200, 120);
                GainCardGauge(30);
                PlayCharacterSound(10);
            }
            if (collision == kParried) {
                collision_limit = 1;
                collision = kNoContact;
                NextSequence();
                PlayCharacterSound(11);
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (!sequence_time && !frame_time && !frame) {
            if (sequence == 1) {
                SetAction(kIdle);
            }
            return;
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 10)) {
                speed.x = 20;
            }
            if (EnteredFrame(*this, 11)) {
                speed.x = 0;
                PlayCharacterSound(12);
                collision = kNoContact;
                collision_limit = 1;
                current_pose.collision_limit = 1;
            }
            if (EnteredFrame(*this, 12)) {
                float parameters[] = {60, 0, 0};
                Spawn(821, position.x + 150 * direction, position.y + 115,
                      direction, 1, parameters, 3);
            }
        }
        return;
    case 540:
    case 541:
        SlashChain(*this);
        return;
    case 545:
        LungingSlash(*this, 30, 0.5f);
        return;
    case 546:
        LungingSlash(*this, 45, 0.35f);
        return;
    case 550:
        Dive(*this, false, false);
        return;
    case 551:
        Dive(*this, false, true);
        return;
    case 552:
        Dive(*this, true, false);
        return;
    case 553:
        Dive(*this, true, true);
        return;
    case 560:
        GroundCompanionSkill(*this, 4, true);
        return;
    case 561:
        GroundCompanionSkill(*this, 7, true);
        return;
    case 565:
    case 566:
        GroundCompanionSkill(*this, 5, false);
        return;
    case 570:
        GroundCompanionSkill(*this, 6, false);
        return;
    case 571:
        GroundCompanionSkill(*this, 8, false);
        return;
    case 572:
        AirCompanionSkill(*this, 6);
        return;
    case 573:
        AirCompanionSkill(*this, 8);
        return;

    // Spell cards
    case 600:
        if (frame <= 6 || frame >= 11) {
            CheckLedge();
        }
        SetSpellBackground(3, 2);
        if (action_data[0] == 0 && collision == kHitContact) {
            action_data[0] = 1;
            float parameters[] = {0, 0, 0};
            Spawn(850, position.x, position.y + 100, direction, 1, parameters, 3);
            PlayCharacterSound(51);
        }
        if (action_data[0] == 0 && collision != kNoContact) {
            action_data[0] = 1;
            SetFrame(9);
            speed.x = 25;
            return;
        }
        AdvanceOrIdle(*this);
        if (sequence == 0) {
            DashSpell(*this, 600);
        }
        return;
    case 601:
        WheelSpell(*this, 851, 52);
        return;
    case 602:
        EchoSpell(*this, 852, false);
        return;
    case 603:
        FlurrySpell(*this);
        return;
    case 604:
        WheelSpell(*this, 854, 53);
        return;
    case 605:
        EchoSpell(*this, 855, true);
        return;
    case 606:
        if (frame <= 6 || frame >= 11) {
            CheckLedge();
        }
        SetSpellBackground(3, 2);
        if (frame >= 7 && frame <= 10) {
            DashParticles(*this);
        }
        AdvanceOrIdle(*this);
        if (sequence == 0) {
            DashSpell(*this, 606);
        }
        return;
    case 607:
        CheckLedge();
        SetSpellBackground(3, 2);
        AdvanceOrIdle(*this);
        if (sequence == 0) {
            if (EnteredFrame(*this, 3)) {
                CastSpell(*this, 0, 90);
            }
            if (EnteredFrame(*this, 6)) {
                float parameters[] = {0, 0, 0};
                Spawn(857, position.x + 50 * direction, position.y - 20,
                      direction, 1, parameters, 3);
                PlayCharacterSound(55);
                ShakeCamera(10);
            }
        }
        return;
    case 608:
        CounterSpell(*this);
        return;
    case 612:
        RepeatedStrike(*this);
        return;
    case 695:
        CheckLedge();
        AdvanceOrIdle(*this);
        if (sequence == 0 && EnteredFrame(*this, 5)) {
            PlayCommonSound(55);
            CreateEffect(140, position.x, position.y + 100, direction, 1);
            CreateEffect(140, position.x, position.y + 100, direction, 1);
            CreateEffect(140, position.x, position.y + 100, direction, 1);
            CreateEffect(141, position.x, position.y + 100, direction, -1);
            CreateEffect(142, position.x, position.y, direction, -1);
        }
        return;
    case 696:
        CheckLedge();
        if (Advance() || EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 4)) {
                speed.x = 20;
            }
            if (EnteredFrame(*this, 5)) {
                PlayCommonSound(29);
            }
            if (frame >= 5) {
                BrakeForward(*this, 2);
            }
        }
        return;

    // Story actions
    case 710:
        StoryWheel(*this);
        return;
    case 720:
        StoryBarrage(*this);
        return;
    case 730:
        CheckLedge();
        AdvanceStory(*this);
        if (sequence == 0 && EnteredFrame(*this, 11)) {
            float parameters[] = {0, 10, 5};
            Spawn(902, position.x + 100 * direction, position.y, direction, 1, parameters, 3);
            PlayCharacterSound(52);
            ShakeCamera(10);
        }
        return;
    case 731:
        CheckLedge();
        AdvanceStory(*this);
        if (sequence == 0 && EnteredFrame(*this, 6)) {
            float parameters[] = {0, 120, 6};
            Spawn(902, position.x + 100 * direction, position.y - 20, direction, 1, parameters, 3);
            PlayCharacterSound(55);
            ShakeCamera(10);
        }
        return;
    case 740:
        AdvanceOrIdle(*this);
        if (sequence == 0) {
            StoryDash(*this, true);
        }
        if (sequence == 1 && ApproachCenter(*this)) {
            return;
        }
        if (sequence == 2) {
            position.x = 640;
            position.y = 350;
        }
        return;
    case 770:
        AdvanceStory(*this);
        if (sequence == 0 && EnteredFrame(*this, 7)) {
            story_card_captured = true;
            ShowStoryCard(-1);
            SetSpellBackground(2, -1);
            RestoreHealth();
            counters[4] = 0;
            counters[story::kStep] = 1;
            counters[1] = 0;
            counters[story::kTimer] = 0;
            counters[0] = 0;
            PlayCommonSound(23);
        }
        return;
    case 795:
        if (sequence == 0) {
            speed.y -= 0.3f;
            if (IsLanding()) {
                SetSequence(1);
                position.y = GroundHeight();
                Stop();
                PlayCommonSound(30);
                return;
            }
        }
        AdvanceStory(*this);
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
