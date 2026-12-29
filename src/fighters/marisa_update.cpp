#include "fighters/marisa.h"

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/flight_update.h"
#include "fighters/marisa_shots.h"
#include "fighters/marisa_skills.h"
#include "fighters/marisa_spells.h"
#include "fighters/marisa_story.h"
#include "fighters/spell_update.h"
#include "fighters/story_defense.h"
#include "fighters/story_motion.h"

namespace {

using namespace action_update;

__forceinline void StoryDefense(Marisa& fighter) {
    if (fighter.cards >= 1) {
        switch (fighter.hand[0].id) {
        case 0:
        case 1:
        case 2:
        case 3:
            story::ApplyArmor(fighter, 0.25f, 2, 3.5f, 5);
            break;
        case 4:
        case 5:
        case 6:
        case 7:
            story::ApplyArmor(fighter, 0.25f, 1, 4, 7);
            break;
        case 8:
        case 9:
        case 10:
        case 11:
            story::ApplyArmor(fighter, 0.25f, 1, 3, 6);
            break;
        }
    }
    if (fighter.story_armor_state == 1) {
        if (fighter.accumulated_damage >= fighter.max_hp && !fighter.knocked_out) {
            story::StartBreak(fighter);
            if (fighter.cards >= 1) {
                switch (fighter.hand[0].id) {
                case 0:
                case 1:
                case 2:
                case 3:
                    fighter.break_time = 300;
                    fighter.break_duration = 300;
                    break;
                case 4:
                case 5:
                case 6:
                case 7:
                    fighter.break_time = 300;
                    fighter.break_duration = 300;
                    break;
                case 8:
                case 9:
                case 10:
                case 11:
                    fighter.break_time = 300;
                    fighter.break_duration = 300;
                    break;
                }
            }
        }
        if (fighter.hp <= 0) {
            fighter.story_armor_state = 2;
        }
    }
    story::UpdateBreak(fighter);
}

// The fast modes target 12 but compare each step to 3 before snapping.
// This makes an attack accelerate immediately from the idle orbit.
__forceinline void ApproachOrbitSpeed(Marisa& fighter, float target, float threshold) {
    if (fighter.orbit_speed > target) {
        fighter.orbit_speed -= 0.1f;
        if (fighter.orbit_speed < threshold) {
            fighter.orbit_speed = target;
        }
    }
    if (fighter.orbit_speed < target) {
        fighter.orbit_speed += 0.1f;
        if (fighter.orbit_speed > threshold) {
            fighter.orbit_speed = target;
        }
    }
}

__forceinline void ResetOrbit(Marisa& fighter) {
    fighter.orbit_time = 0;
    fighter.orbit_attack_time = 0;
    fighter.orbit_mode = 0;
    fighter.orbit_angle = 0;
    fighter.orbit_speed = 0;
}

__forceinline void UpdateOrbit(Marisa& fighter) {
    if (fighter.orbit_time > 0) {
        if (fighter.action >= 600 && fighter.action != 615) {
            ResetOrbit(fighter);
        }
        if (fighter.action != 615 && fighter.orbit_mode != 50) {
            --fighter.orbit_time;
            --fighter.orbit_attack_time;
        }
        if (fighter.hp <= 0 || fighter.opponent->hp <= 0) {
            fighter.orbit_time = 0;
            fighter.orbit_attack_time = 0;
            fighter.orbit_mode = 0;
        }
        if (fighter.orbit_mode != 50) {
            if (fighter.action >= 50 && fighter.action <= Character::kLastHit) {
                fighter.orbit_attack_time = 0;
                fighter.orbit_mode = 0;
            }
            if (fighter.orbit_attack_time <= 0) {
                fighter.orbit_attack_time = 0;
                fighter.orbit_mode = 0;
            }
        }
        if (fighter.orbit_mode == 0) {
            ApproachOrbitSpeed(fighter, 3, 3);
        }
        if (fighter.orbit_mode >= 1 && fighter.orbit_mode <= 7) {
            ApproachOrbitSpeed(fighter, 12, 3);
            if (fighter.orbit_attack_time % 5 == 0 && fighter.orbit_mode == 1 &&
                fighter.orbit_attack_time > 0) {
                fighter.orbit_mode = static_cast<short>(RandomRange(4) + 2);
            }
        }
        if (fighter.orbit_mode == 8) {
            ApproachOrbitSpeed(fighter, 0.5f, 0.5f);
        }
        if (fighter.orbit_mode == 50) {
            ApproachOrbitSpeed(fighter, 12, 3);
        }
        fighter.orbit_angle -= fighter.orbit_speed;
    } else {
        ResetOrbit(fighter);
    }
}

__forceinline void BeginRisingStrike(Marisa& fighter, bool release = false) {
    if (release) {
        fighter.charging = 0;
    }
    if (!fighter.sequence) {
        if (fighter.speed.x > 0) {
            fighter.speed.x -= 0.75f;
        }
        if (fighter.speed.x < 0) {
            fighter.speed.x = 0;
        }
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.PlayCharacterSound(17);
        fighter.speed.x = 15.5f;
        fighter.speed.y = 4;
        fighter.gravity.y = 0.55f;
    }
}

__forceinline void RisingStrike(Marisa& fighter) {
    if (fighter.sequence == 0 || fighter.sequence == 1 || fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    if (fighter.frame < 2) {
        BeginRisingStrike(fighter, !fighter.input.buttons[0]);
    } else {
        BeginRisingStrike(fighter);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.PlayCharacterSound(17);
        fighter.speed.x = 18.5f;
        fighter.speed.y = 7.5f;
        fighter.gravity.y = 0.55f;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kIdle);
    }
    if (fighter.sequence == 1) {
        if (!fighter.charging && fighter.sequence_time < 2) {
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time > 12) {
            fighter.SetSequence(3);
            return;
        }
        if (fighter.sequence_time == 2) {
            fighter.CreateEffect(62, fighter.position.x,
                                 fighter.position.y + 68, fighter.direction, 1);
        }
    }
    if (fighter.sequence == 3 || fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.PlayCharacterSound(18);
            if (fighter.sequence == 2) {
                fighter.SetSequence(4);
            } else {
                fighter.SetSequence(5);
            }
            fighter.position.y = fighter.GroundHeight();
            fighter.speed.y = 0;
            fighter.speed.x = 5;
            return;
        }
    }
    if (fighter.sequence == 4 || fighter.sequence == 5) {
        BrakeForward(fighter, 0.5f);
    }
}

__forceinline bool LandDuringStrike(Marisa& fighter) {
    if (!fighter.input.buttons[0]) {
        fighter.charging = 0;
    }
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding()) {
        Land(fighter);
        return true;
    }
    return false;
}

template<bool downward, bool charged>
__forceinline void FireAirStrike(Marisa& fighter) {
    fighter.PlayCharacterSound(1);
    fighter.speed.x = downward ? -4.0f : -8.0f;
    fighter.speed.y = downward ? 8.0f : 7.0f;
    fighter.gravity.y = 0.5f;
    float parameters[3];
    parameters[0] = downward ? 60.0f : 0.0f;
    if (charged) {
        parameters[1] = 20;
        // Action 804 reads only angle and speed. Retail passes a third
        // slot without writing it, unlike the normal strike below.
#ifndef TH123_MATCH_RETAIL_LAYOUT
        parameters[2] = 0;
#endif
        fighter.Spawn(804, fighter.position.x + fighter.direction * (downward ? 30 : 67),
                      fighter.position.y + (downward ? 30 : 110),
                      fighter.direction, 1, parameters, 3);
        fighter.collision = AttackObject::kHitContact;
    } else {
        parameters[1] = downward ? 1.0f : 0.0f;
        parameters[2] = 1;
        fighter.Spawn(848, fighter.position.x + fighter.direction * (downward ? 30 : 67),
                      fighter.position.y + (downward ? 30 : 110),
                      fighter.direction, 1, parameters, 3);
    }
}

template<bool downward>
__forceinline void AirStrike(Marisa& fighter) {
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 3) && fighter.charging == 1) {
            fighter.NextSequence();
            return;
        }
        if (EnteredFrame(fighter, 5)) {
            FireAirStrike<downward, false>(fighter);
        }
    }
    if (fighter.sequence == 1) {
        if (fighter.frame == 0) {
            if (!fighter.charging && fighter.sequence_time < 5) {
                fighter.SetSequence(0);
                fighter.frame = 3;
                return;
            }
            if (fighter.sequence_time == 5) {
                fighter.CreateEffect(62, fighter.position.x - fighter.direction * 70,
                                     fighter.position.y + 180, fighter.direction, 1);
            }
        }
        if (EnteredFrame(fighter, 3)) {
            FireAirStrike<downward, true>(fighter);
        }
    }
}

__forceinline void Backstep(Marisa& fighter, bool escape) {
    if (fighter.sequence == 0 || fighter.sequence == 3) {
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
            fighter.gravity.y = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(3);
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        if (escape) {
            fighter.speed.x = 0;
            fighter.gravity.y = 0;
        } else {
            fighter.Stop();
        }
        return;
    }
    if (escape) {
        if (EnteredSequence(fighter, 1) && !fighter.action_data[0]) {
            fighter.action_data[0] = 1;
            fighter.SetHorizontalSpeed(-14);
            fighter.speed.y = 4;
            fighter.gravity.y = 0.5f;
            BackDashBurst(fighter, 80);
        }
    } else if (EnteredSequence(fighter, 1)) {
        fighter.SetHorizontalSpeed(-14);
        fighter.speed.y = 4;
        fighter.gravity.y = 0.5f;
        BackDashBurst(fighter, 80);
    }
}

__forceinline void AirDash(Marisa& fighter, bool back) {
    if (!back) {
        fighter.action_data[0] = 0;
    }
    fighter.SetHorizontalSpeed(back ? -11 : 11);
    fighter.speed.y = 4;
    fighter.gravity.y = 0.5f;
    if (back) {
        BackDashBurst(fighter, 120);
    } else {
        DashBurst(fighter, 80, 110);
    }
}

__forceinline void AccelerateFlight(Marisa& fighter) {
    fighter.action_values[0] += 0.3f;
    if (fighter.action_values[0] > 12) {
        fighter.action_values[0] = 12;
    }
}

} // namespace

void Marisa::Update() {
    using namespace action_update;
    using namespace marisa_update;

    center_x = 0;
    center_y = 106;
    if (control_mode == kStoryOpponent) {
        StoryDefense(*this);
    }
    UpdateOrbit(*this);
    GuardEffect(*this, 57, 94, 60, 100);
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
        SetHorizontalSpeed(6);
        break;
    case kWalkBack:
        CheckLedge();
        SetHorizontalSpeed(-5);
        break;
    case kJump:
        Jump(*this, 0, 16, 0.75f);
        return;
    case kJumpForward:
        Jump(*this, 5, 16, 0.75f);
        return;
    case kJumpBack:
        Jump(*this, -4, 16, 0.75f);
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
        if ((sequence == 0 && frame <= 4) || sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
        }
        if (IsLanding() && sequence < 2) {
            position.y = GroundHeight();
            Stop();
            SetSequence(2);
            return;
        }
        if (FinishWakeup(*this)) {
            return;
        }
        if (sequence == 2 && frame == 3 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        if (sequence == 0 && frame == 5 && !frame_time) {
            speed.y = 6;
            speed.x = 14.5f;
            gravity.y = 0.5f;
        }
        return;
    case 198:
        if ((sequence == 0 && frame <= 3) || sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
        }
        if (IsLanding() && sequence < 2) {
            position.y = GroundHeight();
            Stop();
            SetSequence(2);
            return;
        }
        if (FinishWakeup(*this)) {
            return;
        }
        if (sequence == 2 && frame == 3 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        if (sequence == 0 && frame == 4 && !frame_time) {
            speed.y = 6;
            speed.x = -14.5f;
            gravity.y = 0.5f;
        }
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

    // Dashes and jump cancels
    case kDashForward:
        CheckLedge();
        preserve_speed = true;
        if (speed.x > 12) {
            speed.x -= 0.5f;
            if (speed.x < 12) {
                speed.x = 12;
            }
        }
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
                action_data[0] > 45) {
                SetAction(kDashStop);
                return;
            }
        }
        if (sequence == 0 && frame == 3 && !frame_time) {
            SetHorizontalSpeed(15);
            DashBurst(*this, 80, 80);
        }
        return;
    case kDashBack:
        Backstep(*this, false);
        return;
    case kAirDashForward:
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
        if (sequence == 0 && EnteredFrame(*this, 2)) {
            AirDash(*this, false);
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
        if (sequence == 0 && EnteredFrame(*this, 3)) {
            AirDash(*this, true);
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
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 0, 22.5f, 0.85f);
        return;
    case kJumpCancelForward:
        HighJumpOrLand(*this, 10, 18, 0.85f);
        return;
    case kJumpCancelBack:
        HighJumpOrLand(*this, -10, 18, 0.85f);
        return;
    case 211:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 3, 22.5f, 0.85f);
        return;
    case 212:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 10, 16, 0.7f);
        return;

    // Flight and guard escapes
    case kFlight:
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
        flight_update::ReadDirection(*this);
        if (sequence == 5 || sequence == 6) {
            speed.y -= gravity.y;
        }
        if (sequence > 0 && sequence < 5) {
            flight_update::Steer(*this, 0.5f, 1.5f);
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
        if (IsLanding()) {
            position.y = GroundHeight();
            gravity.y = 0;
            speed.y = 0;
            if (sequence < 5) {
                Reset();
                SetAction(215);
            } else {
                SetAction(kLand);
                Stop();
            }
        }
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
            Land(*this);
            return;
        }
        HighJump(*this, 0, 22.5f, 0.85f);
        return;
    case 221:
        HighJumpOrLand(*this, 10, 18, 0.85f);
        return;
    case kEscapeDownBack:
        HighJumpOrLand(*this, -10, 18, 0.85f);
        return;
    case kEscapeForward:
        CheckLedge();
        preserve_speed = true;
        Advance();
        if (EnteredSequence(*this, 1) && !action_data[0]) {
            SetHorizontalSpeed(7.5f);
            DashBurst(*this, 80, 80);
        }
        if (sequence == 1) {
            DashDust(*this, false);
            ++action_data[0];
            if ((direction * input.horizontal <= 0 && action_data[0] > 15) ||
                action_data[0] > 45) {
                SetAction(kDashStop);
                return;
            }
        }
        return;
    case kEscapeBack:
        Backstep(*this, true);
        return;
    case kEscapeAirBack:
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
            AirDash(*this, true);
        }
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
            AirDash(*this, false);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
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
        if (EnteredFrame(*this, 4)) {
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
            BrakeForward(*this, 1.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            speed.x = 30;
        }
        if (EnteredFrame(*this, 4)) {
            speed.x = 10;
            PlayCommonSound(27);
            preserve_speed = false;
        }
        if (frame > 3) {
            BrakeForward(*this, 0.5f);
        }
        return;
    case 302:
        RisingStrike(*this);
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
        if (speed.x > 0) {
            BrakeForward(*this, 2);
        }
        if (!input.buttons[0]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence && EnteredFrame(*this, 4)) {
            if (charging == 1) {
                NextSequence();
                CreateEffect(62, position.x + direction * 75, position.y + 98, direction, 1);
                return;
            }
            speed.x = 15;
            PlayCommonSound(28);
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                speed.x = 25;
                PlayCommonSound(28);
            }
            if (EnteredFrame(*this, 4)) {
                speed.x = 0;
            }
        }
        return;
    case 305:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame > 4) {
            BrakeForward(*this, 1);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            PlayCommonSound(28);
        }
        return;
    case 306:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        if (sequence == 1 && sequence_time > 12) {
            NextSequence();
        }
        AdvanceOrFall(*this);
        if (!sequence && frame == 1 && !frame_time) {
            PlayCommonSound(27);
        }
        return;
    case 307:
        if (LandDuringStrike(*this)) {
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        AirStrike<false>(*this);
        return;
    case 308:
        if (LandDuringStrike(*this)) {
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        AirStrike<true>(*this);
        return;
    case 309:
        speed.y -= gravity.y;
        if (speed.x > 0) {
            speed.x -= 0.3f;
            if (speed.x < 2) {
                speed.x = 2;
            }
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (!sequence && frame == 3 && !frame_time) {
            PlayCommonSound(29);
            speed.x = 10;
            speed.y = 15;
            gravity.y = 0.85f;
        }
        if (EnteredFrame(*this, 4)) {
            collision_limit = 1;
            collision = kNoContact;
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
                SetAction(kStandUp);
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
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame > 5) {
            BrakeForward(*this, 3);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            speed.x = 15;
            float parameters[] = {0, 0, 0};
            Spawn(848, position.x, position.y, direction, 1, parameters, 3);
        }
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(29);
            preserve_speed = false;
        }
        return;

    // Shots
    case 400:
        GroundStars<false>(*this);
        return;
    case 401:
        GroundStars<true>(*this);
        return;
    case 402:
        LowStars(*this);
        return;
    case 404:
        if (TouchDown(*this, 3)) {
            SetSequence(3);
            SettleShot(*this);
            return;
        }
        AirStars<false>(*this);
        return;
    case 406:
        if (TouchDown(*this, 3)) {
            SetSequence(3);
            SettleShot(*this);
            return;
        }
        AirStars<true>(*this);
        return;
    case 408:
        CheckLedge();
        BrakeForward(*this, 0.75f);
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 6)) {
            PlayCharacterSound(1);
            float parameters[] = {0, 2, 1};
            Spawn(848, position.x + direction * 106, position.y + 103, direction, 1, parameters, 3);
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
        Beam<false>(*this);
        return;
    case 411:
        CheckLedge();
        CheckBeamInput(*this);
        if (sequence == 2 && frame == 2 && !frame_time) {
            GainCardGauge(50);
            Aim(*this, -10, 10);
            PlayCharacterSound(4);
            collision = kHitContact;
            SpendSpirit(200, 60);
            float parameters[] = {0, 0, 4};
            if (action_data[4] == 1) {
                Spawn(803, position.x + direction * 44,
                      position.y + 85, direction, 1, parameters, 3);
            } else {
                Spawn(803, position.x + direction * 44,
                      position.y + 85, direction, 1, parameters, 3);
            }
        }
        AdvanceOrIdle(*this);
        if (HoldBeam(*this)) {
            NextSequence();
            return;
        }
        return;
    case 412:
        CheckLedge();
        CheckBeamInput(*this);
        if (sequence == 2 && frame == 1 && !frame_time) {
            PlayCharacterSound(7);
            float parameters[] = {0, action_values[0] / 40, 0};
            collision = kHitContact;
            SpendSpirit(200, 60);
            GainCardGauge(50);
            Spawn(802, position.x + direction * 70, position.y + 162, direction, 1, parameters, 3);
        }
        AdvanceOrIdle(*this);
        if (sequence == 1 && sequence_time > 4) {
            if (charging) {
                action_values[0] += 1;
            }
            if (!charging || sequence_time > 40) {
                NextSequence();
                return;
            }
        }
        return;
    case 414:
        Beam<true>(*this);
        return;
    case 415:
        if (TouchDown(*this, 6)) {
            SetSequence(6);
            SettleShot(*this);
            return;
        }
        CheckBeamInput(*this);
        if (sequence == 2 && frame == 2 && !frame_time) {
            PlayCharacterSound(4);
            collision = kHitContact;
            SpendSpirit(200, 60);
            GainCardGauge(50);
            // Both charge variants still build separate but identical
            // argument arrays before converging at the spawn call.
            if (action_data[4] == 1) {
                FireAirSpread(*this);
            } else {
                FireAirSpread(*this);
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 6)) {
            SetAction(kFalling);
            return;
        }
        if (HoldBeam(*this)) {
            NextSequence();
            return;
        }
        if (sequence == 5 && EnteredFrame(*this, 5)) {
            gravity.y = 0.6f;
        }
        return;
    case 416:
        if (sequence == 1) {
            CheckLedge();
        }
        if (!sequence) {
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
            SetAction(kFalling);
            return;
        }
        if (!sequence && EnteredFrame(*this, 5)) {
            PlayCharacterSound(2);
            speed.x = -4;
            speed.y = 8;
            gravity.y = 0.5f;
            float parameters[] = {60, 0, 0};
            collision = kHitContact;
            SpendSpirit(200, 60);
            GainCardGauge(50);
            Spawn(801, position.x + direction * 30, position.y + 30, direction, 1, parameters, 3);
        }
        return;
    case 418:
        CheckLedge();
        BrakeForward(*this, 0.5f);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            float parameters[] = {0, 0, 0};
            Spawn(848, position.x, position.y, direction, 1, parameters, 3);
        }
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(29);
            preserve_speed = false;
        }
        return;

    // The orbit spell substitutes these actions for the ordinary shots.
    case 420:
        CheckLedge();
        AdvanceOrIdle(*this);
        if (sequence == 1 && sequence_time >= 2) {
            NextSequence();
            return;
        }
        if (sequence == 2 && EnteredFrame(*this, 2)) {
            BeginOrbitShot(*this);
        }
        return;
    case 421:
        CheckLedge();
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (sequence == 2 && EnteredFrame(*this, 2)) {
            BeginOrbitShot(*this);
        }
        return;
    case 422:
        if (LandShot(*this, 3)) {
            return;
        }
        AdvanceOrIdle(*this);
        if (sequence == 1 && sequence_time >= 2) {
            NextSequence();
            return;
        }
        if (sequence == 2 && EnteredFrame(*this, 2)) {
            collision = kHitContact;
            speed.x = -6;
            speed.y = 6;
            gravity.y = 0.5f;
            orbit_attack_time = 40;
            orbit_mode = 1;
            action_data[0] = 1;
            SpendSpirit(200, 45);
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
            return;
        }
        return;
    case 430:
        CheckLedge();
        CheckBeamInput(*this);
        if (sequence == 2 && frame == 2 && !frame_time) {
            SpendSpirit(200, 60);
            orbit_attack_time = 60;
            orbit_mode = 8;
            collision = kHitContact;
            GainCardGauge(50);
        }
        AdvanceOrIdle(*this);
        if (sequence == 1 && sequence_time > 10) {
            NextSequence();
            return;
        }
        if (sequence == 3 && sequence_time > 20) {
            NextSequence();
            return;
        }
        return;
    case 431:
        CheckLedge();
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (sequence == 2 && EnteredFrame(*this, 2)) {
            collision = kHitContact;
            orbit_attack_time = 60;
            orbit_mode = 8;
            action_data[0] = 1;
            SpendSpirit(200, 60);
        }
        if (sequence == 3 && sequence_time > 10) {
            NextSequence();
            return;
        }
        return;
    case 432:
        if (LandShot(*this, 5)) {
            return;
        }
        if (sequence == 2 && frame == 2 && !frame_time) {
            SpendSpirit(200, 60);
            collision = kHitContact;
            orbit_attack_time = 60;
            orbit_mode = 8;
            GainCardGauge(50);
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 5)) {
            SetAction(kFalling);
            return;
        }
        if (sequence == 1) {
            speed.y -= 0.01f;
            if (sequence_time > 10) {
                NextSequence();
                return;
            }
        }
        if (sequence == 3 && sequence_time > 20) {
            NextSequence();
            return;
        }
        if (sequence == 4 && EnteredFrame(*this, 5)) {
            gravity.y = 0.6f;
        }
        return;
    case 500:
        BroomRide(*this);
        return;
    case 504:
        if (sequence == 3) {
            CheckLedge();
        }
        skill_index = 0;
        if (sequence == 0 || sequence == 1 || sequence == 2) {
            SkillLanding(*this, 3);
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1) && skill_levels[0] >= 1) {
            NextSequence();
        }
        return;
    case 505:
        LaunchBroom<false>(*this);
        return;
    case 506:
        LaunchBroom<true>(*this);
        return;
    case 510:
    case 512:
        BroomSpin<false>(*this);
        return;
    case 511:
    case 513:
        BroomSpin<true>(*this);
        return;
    case 520:
        RisingBroom<false, false>(*this);
        return;
    case 521:
        RisingBroom<true, false>(*this);
        return;
    case 525:
        RisingBroom<false, true>(*this);
        return;
    case 526:
        RisingBroom<true, true>(*this);
        return;
    case 530:
        UpwardShot<false>(*this);
        return;
    case 531:
        UpwardShot<true>(*this);
        return;
    case 540:
        ChargeBottle<false, 1>(*this);
        return;
    case 541:
        ChargeBottle<false, 2>(*this);
        return;
    case 542:
        ChargeBottle<true, 1>(*this);
        return;
    case 543:
        ChargeBottle<true, 2>(*this);
        return;
    case 545:
        TossBottle<false>(*this);
        return;
    case 546:
        TossBottle<true>(*this);
        return;
    case 547:
        AirTossBottle<false>(*this);
        return;
    case 548:
        AirTossBottle<true>(*this);
        return;
    case 550:
        ThrowFlask<false>(*this);
        return;
    case 551:
        ThrowFlask<true>(*this);
        return;
    case 552:
        AirThrowFlask<false>(*this);
        return;
    case 553:
        AirThrowFlask<true>(*this);
        return;
    case 560:
        StarStream<false, 1>(*this);
        return;
    case 561:
        StarStream<false, 2>(*this);
        return;
    case 562:
        StarStream<true, 1>(*this);
        return;
    case 563:
        StarStream<true, 2>(*this);
        return;
    case 565:
        AimedStream<false, 1>(*this);
        return;
    case 566:
        AimedStream<false, 2>(*this);
        return;
    case 567:
        AimedStream<true, 1>(*this);
        return;
    case 568:
        AimedStream<true, 2>(*this);
        return;
    case 570:
        FanStream<false, false>(*this);
        return;
    case 571:
        FanStream<false, true>(*this);
        return;
    case 572:
        FanStream<true, false>(*this);
        return;
    case 573:
        FanStream<true, true>(*this);
        return;
    case 599:
        ScatterGroundStars(*this);
        return;
    case 600:
        GroundBeam<false>(*this);
        return;
    case 601:
        GroundBeam<true>(*this);
        return;
    case 602:
        HighBeam(*this);
        return;
    case 603:
        SteerBeam(*this);
        return;
    case 604:
        StarRing(*this);
        return;
    case 605:
        BroomCharge(*this);
        return;
    case 606:
        RisingCharge(*this);
        return;
    case 607:
        Dive(*this);
        return;
    case 608:
        WaveStream<false>(*this);
        return;
    case 658:
        WaveStream<true>(*this);
        return;
    case 609:
        ScatterRing(*this);
        return;
    case 610:
        SpiralBlast(*this);
        return;
    case 611:
        RecoilBlast(*this);
        return;
    case 612:
        ScatterBottles(*this);
        return;
    case 613:
        DropBottle(*this);
        return;
    case 614:
        ThrowColumn(*this);
        return;
    case 615:
        OrbitSpell(*this);
        return;
    case 619:
        FinalBeam(*this);
        return;
    case 695:
        SystemCard(*this, 4);
        return;
    case 696:
        CheckLedge();
        if (frame > 5) {
            BrakeForward(*this, 3);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            speed.x = 15;
            float parameters[] = {0, 0, 0};
            Spawn(848, position.x, position.y, direction, 1, parameters, 3);
        }
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(29);
            preserve_speed = false;
        }
        return;
    case 707:
        story::Dash(*this);
        return;
    case 708:
        story::Backstep(*this, true);
        return;
    case 710:
        StorySpiral(*this);
        return;
    case 720:
        StoryVolley(*this);
        return;
    case 721:
        AirStoryVolley(*this);
        return;
    case 730:
        StoryBeam(*this);
        return;
    case 733:
        SpinningStoryBeam(*this);
        return;
    case 770:
        if (Advance()) {
            SetAction(kIdle);
        }
        if (!sequence && EnteredFrame(*this, 5)) {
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
