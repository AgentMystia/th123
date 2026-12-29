#include "fighters/meirin.h"

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/flight_update.h"
#include "fighters/meirin_shots.h"
#include "fighters/meirin_skills.h"
#include "fighters/meirin_spells.h"
#include "fighters/meirin_story.h"
#include "fighters/meirin_update.h"
#include "fighters/spell_update.h"
#include "fighters/story_defense.h"
#include "fighters/story_motion.h"

namespace {

using namespace action_update;
using namespace meirin_update;

__forceinline void StoryDefense(Meirin& fighter) {
    if (fighter.cards >= 1) {
        switch (fighter.hand[0].id) {
        case 0:
        case 1:
        case 2:
        case 3:
            story::ApplyArmor(fighter, 0.25f, 2, 4, 7.5f);
            break;
        case 4:
        case 5:
        case 6:
        case 7:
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
                }
            }
        }
        if (fighter.hp <= 0) {
            fighter.story_armor_state = 2;
        }
    }
    story::UpdateBreak(fighter);
}

// A single counter ends on non-hit contact. The higher level instead
// doubles the damage bonus and suspends card gain until the timer runs out.
__forceinline void UpdateCounter(Meirin& fighter) {
    if (fighter.counter_time > 0) {
        --fighter.counter_time;
        if (fighter.hp <= 0 || fighter.counter_time <= 0 ||
            (fighter.collision != AttackObject::kNoContact &&
             fighter.collision != AttackObject::kHitContact && fighter.forced_counters == 1)) {
            fighter.forced_counters = 0;
        }
        if (fighter.forced_counters == 1) {
            float scale = 1;
            if (fighter.skill_levels[9] >= 2) {
                scale += (fighter.skill_levels[9] - 1) * 0.1f;
            }
            fighter.counter_damage_scale *= scale;
        }
        if (fighter.forced_counters >= 2) {
            fighter.card_gain_scale = 0;
            fighter.counter_damage_scale *= 2;
        }
        if (fighter.forced_counters <= 0) {
            fighter.counter_time = 0;
        }
        if (fighter.yellow_tint_time <= 0 && fighter.rainbow_time <= 0 &&
            fighter.render_mode != kGrayscale) {
            if (fighter.render_mode == kNormal) {
                fighter.render_mode = kColor;
            }
            fighter.counter_tint_angle += 8;
            fighter.mode_color.green = fighter.mode_color.red =
                static_cast<unsigned char>(64 - Cos(fighter.counter_tint_angle) * 64);
        }
    } else if (fighter.yellow_tint_time <= 0 && fighter.rainbow_time <= 0 &&
               fighter.render_mode != kGrayscale && fighter.render_mode != kNormal) {
        fighter.render_mode = kNormal;
    }
}

__forceinline void Backstep(Meirin& fighter, bool escape, bool story = false) {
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
    if (story) {
        if (EnteredSequence(fighter, 1)) {
            fighter.speed.x = fighter.story_jump_speed.x;
            fighter.speed.y = fighter.story_jump_speed.y;
            fighter.gravity.y = fighter.story_jump_gravity;
            BackDashBurst(fighter, 80);
        }
    } else if (escape) {
        if (EnteredSequence(fighter, 1) && !fighter.action_data[0]) {
            fighter.action_data[0] = 1;
            fighter.SetHorizontalSpeed(-15);
            fighter.speed.y = 5;
            fighter.gravity.y = 0.5f;
            BackDashBurst(fighter, 80);
        }
    } else if (EnteredSequence(fighter, 1)) {
        fighter.SetHorizontalSpeed(-15);
        fighter.speed.y = 5;
        fighter.gravity.y = 0.5f;
        BackDashBurst(fighter, 80);
    }
}

__forceinline void AirDash(Meirin& fighter, bool back) {
    if (!back) {
        fighter.action_data[0] = 0;
    }
    fighter.SetHorizontalSpeed(back ? -10 : 10);
    fighter.speed.y = 4;
    fighter.gravity.y = 0.45f;
    if (back) {
        BackDashBurst(fighter, 120);
    } else {
        DashBurst(fighter, 80, 110);
    }
}

__forceinline void AccelerateFlight(Meirin& fighter, float limit) {
    fighter.action_values[0] += 0.3f;
    if (fighter.action_values[0] > limit) {
        fighter.action_values[0] = limit;
    }
}

__forceinline void StepStrike(Meirin& fighter, float speed) {
    if (InterruptGroundAttack(fighter, false)) {
        return;
    }
    if (fighter.preserve_speed) {
        BrakeSlide(fighter, 0.5f);
    } else if (fighter.frame >= 3) {
        BrakeForward(fighter, 0.5f);
    }
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 1)) {
        fighter.speed.x = speed;
    }
    if (EnteredFrame(fighter, 3)) {
        fighter.speed.x = 3;
        fighter.PlayCommonSound(29);
    }
}

__forceinline void ChargeLowStrike(Meirin& fighter) {
    if (InterruptGroundAttack(fighter, true)) {
        return;
    }
    if (fighter.speed.x > 0) {
        BrakeForward(fighter, 0.3f);
    }
    if (!fighter.input.buttons[0]) {
        fighter.charging = 0;
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kCrouching);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kCrouching);
        return;
    }
    if (fighter.sequence == 0 && EnteredFrame(fighter, 3)) {
        if (fighter.charging == 1) {
            fighter.NextSequence();
            fighter.CreateEffect(62, fighter.position.x - fighter.direction * 33,
                                 fighter.position.y + 23, fighter.direction, 1);
            return;
        }
        fighter.speed.x = 5;
        fighter.PlayCommonSound(29);
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 1)) {
        fighter.speed.x = 6;
        fighter.PlayCommonSound(29);
    }
}

__forceinline void StrikeAgain(Meirin& fighter) {
    fighter.collision_limit = 1;
    fighter.collision = AttackObject::kNoContact;
    fighter.PlayCommonSound(29);
}

} // namespace

void Meirin::Update() {
    using namespace action_update;
    using namespace meirin_update;

    center_x = 0;
    center_y = 106;
    if (control_mode == kStoryOpponent) {
        StoryDefense(*this);
    }
    GuardEffect(*this, 57, 94, 60, 100);
    UpdateCounter(*this);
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
        SetHorizontalSpeed(7);
        break;
    case kWalkBack:
        CheckLedge();
        SetHorizontalSpeed(-7);
        break;
    case kJump:
        Jump(*this, 0, 17.5f, 0.85f);
        return;
    case kJumpForward:
        Jump(*this, 6, 17.5f, 0.85f);
        return;
    case kJumpBack:
        Jump(*this, -6, 17.5f, 0.85f);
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
        if (sequence == 3 && frame == 1 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        if (EnteredSequence(*this, 1)) {
            speed.y = 6;
            speed.x = 14.5f;
            gravity.y = 0.5f;
        }
        return;
    case 198:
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
        if (sequence == 3 && frame == 1 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        if (EnteredSequence(*this, 1)) {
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
        if (!sequence && frame == 7 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        return;

    // Dashes and jump cancels
    case kDashForward:
        CheckLedge();
        preserve_speed = true;
        if (speed.x > 13.5f) {
            speed.x -= 0.5f;
            if (speed.x < 13.5f) {
                speed.x = 13.5f;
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
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(15);
            DashBurst(*this, 80, 80);
        }
        return;
    case kDashBack:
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
            SetAction(Character::kIdle);
            Stop();
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-15);
            speed.y = 5;
            gravity.y = 0.5f;
            BackDashBurst(*this, 80);
        }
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
        if (EnteredSequence(*this, 1)) {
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
        if (EnteredSequence(*this, 1)) {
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
        HighJump(*this, 0, 22.5f, 0.8f);
        return;
    case kJumpCancelForward:
        HighJumpOrLand(*this, 10, 18, 0.8f);
        return;
    case kJumpCancelBack:
        HighJumpOrLand(*this, -10, 18, 0.8f);
        return;
    case 211:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 3, 22.5f, 0.8f);
        return;
    case 212:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 10, 17.5f, 0.85f);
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
            AccelerateFlight(*this, 12);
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
            AccelerateFlight(*this, 14.5f);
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
        HighJump(*this, 0, 22.5f, 0.8f);
        return;
    case 221:
        HighJumpOrLand(*this, 10, 18, 0.8f);
        return;
    case kEscapeDownBack:
        HighJumpOrLand(*this, -10, 18, 0.8f);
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
        if (EnteredFrame(*this, 1)) {
            PlayCommonSound(27);
            preserve_speed = false;
        }
        return;
    case 301:
        StepStrike(*this, 7.5f);
        return;
    case 302:
        CheckLedge();
        if (!input.buttons[0]) {
            charging = 0;
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 1)) {
                speed.x = 10;
            }
            if (EnteredFrame(*this, 5)) {
                if (charging) {
                    CreateEffect(62, position.x - direction * 44,
                                         position.y + 53, direction, 1);
                    NextSequence();
                    return;
                }
                speed.x = 17.5f;
                PlayCommonSound(29);
            }
            if (speed.x > 0) {
                BrakeForward(*this, 1);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                speed.x = 18.5f;
                PlayCommonSound(29);
            }
            if (speed.x > 0) {
                BrakeForward(*this, 1);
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
        if (EnteredFrame(*this, 1)) {
            PlayCommonSound(27);
        }
        return;
    case 304:
        ChargeLowStrike(*this);
        return;
    case 305:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame >= 3) {
            BrakeForward(*this, 1.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 2)) {
            PlayCommonSound(28);
            speed.x = 15;
        }
        return;
    case 306:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (sequence == 0 && frame == 2 && !frame_time) {
            PlayCommonSound(28);
        }
        return;
    case 307:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        if (frame >= 6) {
            speed.x -= 0.5f;
            if (speed.x < 3) {
                speed.x = 3;
            }
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 5)) {
                PlayCommonSound(29);
                speed.x = 15;
                speed.y = 7.5f;
                gravity.y = 0.5f;
            }
            if (EnteredFrame(*this, 8)) {
                gravity.y = 0.5f;
            }
        }
        return;
    case 308:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (sequence == 0) {
            if (EnteredFrame(*this, 1)) {
                float parameters[] = {0, 0, 1};
                Spawn(848, position.x, position.y, direction, 1, parameters, 3);
            }
            if (EnteredFrame(*this, 4)) {
                PlayCommonSound(29);
            }
            if (EnteredFrame(*this, 7)) {
                StrikeAgain(*this);
            }
        }
        return;
    case 309:
        speed.y -= gravity.y;
        speed.x -= 0.3f;
        if (speed.x < 2) {
            speed.x = 2;
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(29);
            speed.x = 8;
            speed.y = 14.5f;
            gravity.y = 0.85f;
        }
        if (EnteredFrame(*this, 7)) {
            gravity.y = 0.1f;
        }
        if (EnteredFrame(*this, 8)) {
            StrikeAgain(*this);
        }
        if (EnteredFrame(*this, 10)) {
            gravity.y = 0.5f;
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
        if (sequence == 0 && EnteredFrame(*this, 7)) {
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
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame <= 1) {
            BrakeForward(*this, 2);
        }
        if (frame >= 3) {
            BrakeForward(*this, 1.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 2)) {
            PlayCommonSound(28);
            speed.x = 10;
        }
        return;
    case 322:
        StepStrike(*this, 10);
        return;
    case 323:
        GroundImpact(*this, 0.9f);
        return;
    case 324:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (speed.x > 0) {
            BrakeForward(*this, 0.3f);
        }
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (sequence == 0 && EnteredFrame(*this, 3)) {
            speed.x = 5;
            PlayCommonSound(29);
        }
        return;

    // Ordinary shots
    case 400:
        LightShot(*this, false);
        return;
    case 401:
        CheckLedge();
        CheckCharge(*this, 1);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 5)) {
            FanShot(*this, 20, -20, 100);
        }
        return;
    case 402:
        CheckLedge();
        CheckCharge(*this, 1);
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (EnteredFrame(*this, 3)) {
            float parameters[] = {0, 0, 0};
            Spawn(802, position.x + direction * 140, position.y, direction, 1, parameters, 3);
            PlayCharacterSound(3);
            FinishLightShot(*this);
        }
        return;
    case 404:
        LightShot(*this, true);
        return;
    case 405:
        AirFanShot(*this, 20, -20);
        return;
    case 406:
        AirFanShot(*this, 50, 30);
        return;
    case 408:
        GroundImpact(*this, 0.5f);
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
        if (!BeginHeavyShot(*this, false)) {
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 2) && charging) {
                ChargeHeavyShot(*this, 10, 94);
                return;
            }
            if (EnteredFrame(*this, 4)) {
                RingShot(*this, 0, 16, 0, false);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 3)) {
            RingShot(*this, 0, 20, 6, false);
        }
        return;
    case 411:
        ForwardShot(*this, false);
        return;
    case 412:
        RisingShot(*this);
        return;
    case 414:
        if (!BeginHeavyShot(*this, true)) {
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 2) && charging) {
                ChargeHeavyShot(*this, 10, 94);
                return;
            }
            if (EnteredFrame(*this, 3)) {
                RingShot(*this, 0, 16, 3, true);
            }
            if (EnteredFrame(*this, 7)) {
                gravity.y = 0.5f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                RingShot(*this, 0, 20, 9, false);
            }
            if (EnteredFrame(*this, 5)) {
                gravity.y = 0.5f;
            }
        }
        return;
    case 415:
        ForwardShot(*this, true);
        return;
    case 416:
        if (!BeginHeavyShot(*this, true)) {
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 4) && charging) {
                ChargeHeavyShot(*this, 36, 95);
                return;
            }
            if (EnteredFrame(*this, 6)) {
                RingShot(*this, 45, 16, 3, true);
            }
            if (EnteredFrame(*this, 9)) {
                gravity.y = 0.5f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 3)) {
                RingShot(*this, 45, 16, 3, true);
            }
            if (EnteredFrame(*this, 6)) {
                gravity.y = 0.5f;
            }
        }
        return;
    case 418:
        CheckLedge();
        if (frame >= 4) {
            BrakeForward(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            PlayCommonSound(29);
            preserve_speed = false;
        }
        return;

    // Skill attacks
    // The landing and timeout paths are shared with different moves. Keep
    // them in the dispatcher and share the frame-specific attacks below.
    case 500:
        if (((sequence == 0 || sequence == 3) && frame < 7) ||
            sequence == 2) {
            CheckLedge();
        }
        skill_index = 0;
        if (sequence != 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                speed.y = 0;
                gravity.y = 0;
                position.y = GroundHeight();
                return;
            }
            if (sequence_time >= 60) {
                gravity.y = 0.5f;
                SetAction(Character::kFalling);
                return;
            }
        } else {
            BrakeForward(*this, 2);
        }
        StepRush(*this, 10);
        return;
    case 501:
        if (((sequence == 0 || sequence == 3) && frame < 7) ||
            sequence == 2) {
            CheckLedge();
        }
        skill_index = 0;
        if (sequence != 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                speed.y = 0;
                gravity.y = 0;
                position.y = GroundHeight();
                return;
            }
            if (sequence_time >= 60) {
                gravity.y = 0.5f;
                SetAction(Character::kFalling);
                return;
            }
        } else {
            BrakeForward(*this, 2);
        }
        StepRush(*this, 20);
        return;
    case 505:
        WaveBarrage(*this, 20);
        if (sequence == 2 && EnteredFrame(*this, 2)) {
            EndBarrage(*this);
            ShakeCamera(5);
            PlayCharacterSound(8);
        }
        return;
    case 506:
        WaveBarrage(*this, 30);
        if (sequence == 2) {
            BrakeForward(*this, 0.75f);
            if (EnteredFrame(*this, 1)) {
                speed.x = 15;
            }
            if (EnteredFrame(*this, 2)) {
                EndBarrage(*this);
                PlayCharacterSound(8);
                ShakeCamera(5);
            }
            if (EnteredFrame(*this, 3)) {
                speed.x = 0;
            }
        }
        return;
    case 510:
        LaunchKick(*this, false, 20, 10, 0.75f, 0.75f);
        return;
    case 511:
        LaunchKick(*this, false, 10, 25, 1.25f, 0.5f);
        return;
    case 512:
        LaunchKick(*this, true, 15, 10, 0.5f, 0.5f);
        return;
    case 513:
        LaunchKick(*this, true, 10, 25, 1.25f, 0.5f);
        return;
    case 520:
        RisingWave(*this, false);
        return;
    case 521:
        RisingWave(*this, true);
        return;
    case 525:
        DelayedWave(*this, false);
        return;
    case 526:
        DelayedWave(*this, true);
        return;
    case 530:
        CounterStance(*this, 60);
        return;
    case 531:
        CounterStance(*this, 90);
        return;
    case 540:
        GroundWave(*this, 1, false, 0);
        return;
    case 541:
        GroundWave(*this, 2, false, 0);
        return;
    case 545:
        GroundWave(*this, 1, true, 10);
        return;
    case 546:
        GroundWave(*this, 2, true, 22.5f);
        return;
    case 550:
        DiveKick(*this, 1.25f);
        return;
    case 551:
        DiveKick(*this, 0.75f);
        return;
    case 560:
        RepeatShot(*this, false);
        return;
    case 561:
        RepeatShot(*this, true);
        return;
    case 565:
        ChargeOrb(*this, 1, 20, 90);
        return;
    case 566:
        ChargeOrb(*this, 2, 60, 180);
        return;
    case 570:
        CheckLedge();
        ScatterShot(*this, false, false);
        return;
    case 571:
        CheckLedge();
        ScatterShot(*this, true, false);
        return;
    case 572:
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
        ScatterShot(*this, false, true);
        return;
    case 573:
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
        ScatterShot(*this, true, true);
        return;
    case 599:
        Sweep(*this);
        return;

    // Spell cards
    case 600:
        GroundSpin(*this);
        return;
    case 601:
        AirSpin(*this);
        return;
    case 602:
        LaunchSpell(*this, 852, 102, 2, 1);
        return;
    case 603:
        LaunchSpell(*this, 853, 104, 3, 2);
        return;
    case 604:
        CheckLedge();
        SetSpellBackground(0, 2);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            CastAtAnchor(*this, true);
        }
        if (EnteredFrame(*this, 6)) {
            PlayCharacterSound(106);
            float parameters[] = {-45, 0, 0};
            EmitAtFrame(*this, 854, parameters);
            parameters[2] = 1;
            EmitAtFrame(*this, 854, parameters);
        }
        return;
    case 605:
        ImpactChain(*this);
        return;
    case 606:
        WalkingVolley(*this);
        return;
    case 607:
        SustainedKick(*this);
        return;
    case 608:
        CheckLedge();
        SetSpellBackground(0, 2);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            pending_time_stop = 40;
            PlayCommonSound(23);
            PlayCharacterSound(102);
            CreateEffect(115, position.x + direction * attack_frame->effect_x,
                         position.y - attack_frame->effect_y, direction, 1);
            SpendSpellCard(*this);
        }
        if (EnteredFrame(*this, 6)) {
            PlayCharacterSound(109);
            ShakeCamera(10);
            float parameters[3];
            for (float i = 0; i < 30; ++i) {
                parameters[0] = i * 12;
                parameters[1] = 100;
                parameters[2] = 0;
                EmitAtFrame(*this, 858, parameters);
            }
            parameters[2] = 2;
            EmitAtFrame(*this, 858, parameters);
        }
        return;
    case 609:
        CaptureSpell(*this);
        return;
    case 611:
        CounterSpell(*this);
        return;
    case 695:
        SystemCard(*this, 3);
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

    // Story opponent movement
    case 707:
        CheckLedge();
        if (speed.x > 12) {
            speed.x -= 0.5f;
            if (speed.x < 12) {
                speed.x = 12;
            }
        }
        if (Advance()) {
            SetAction(kStoryIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = 15;
            DashBurst(*this, 80, 80);
        }
        if (sequence == 1) {
            DashDust(*this, false);
            float& remaining = story_walk_speed[0];
            if (remaining <= 0) {
                NextSequence();
                return;
            }
            --remaining;
        }
        if (sequence == 2) {
            BrakeForward(*this, 0.5f);
        }
        return;
    case 708:
        Backstep(*this, false, true);
        return;
    case 710:
        RisingFan(*this);
        return;
    case 711:
        FallingFan(*this);
        return;
    case 712:
        StoryRush(*this);
        return;
    case 720:
        StoryShower(*this, true);
        return;
    case 721:
        StoryShower(*this, false);
        return;
    case 770:
        if (Advance()) {
            SetAction(kStoryIdle);
        }
        if (sequence == 0 && EnteredFrame(*this, 3)) {
            story::BeginArmoredCard(*this, 0);
        }
        return;
    case 788:
        StoryMovement(*this);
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
        if (LandDuringEntrance(*this)) {
            return;
        }
        if (sequence == 1) {
            BrakeForward(*this, 0.75f);
            if (position.x > 480) {
                position.x = 480;
            }
        }
        AdvanceOrIdle(*this);
        return;
    case 798:
        if (LandDuringEntrance(*this)) {
            return;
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
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(4);
                PlayCommonSound(30);
                position.x = 800;
                return;
            }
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
}
