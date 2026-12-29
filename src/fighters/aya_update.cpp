#include "fighters/aya.h"

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/aya_shots.h"
#include "fighters/aya_skills.h"
#include "fighters/aya_spells.h"
#include "fighters/aya_story.h"
#include "fighters/flight_update.h"
#include "fighters/spell_update.h"
#include "fighters/story_update.h"

namespace {

using namespace action_update;

// Aya applies the takeoff velocity on the first frame of sequence 1,
// including when the sequence timer was already running.
__forceinline void JumpFromFrame(Aya& fighter, float x) {
    if (fighter.sequence == 0) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 0 && !fighter.preserve_speed) {
        fighter.Stop();
    }
    if (fighter.sequence > 0) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            Land(fighter);
            return;
        }
    }
    fighter.Advance();
    if (!fighter.frame_time &&
        !fighter.frame && fighter.sequence == 1) {
        fighter.SetHorizontalSpeed(x);
        fighter.speed.y = 18;
        fighter.gravity.y = 0.75f;
        fighter.preserve_speed = false;
    }
}

__forceinline void Wakeup(Aya& fighter, float speed) {
    if ((fighter.sequence == 0 && fighter.frame <= 4) || fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    if (EnteredFrame(fighter, 5)) {
        fighter.Spawn(990, fighter.position.x, fighter.position.y, fighter.direction, 1, 0, 0);
    }
    if (fighter.sequence < 2) {
        fighter.speed.y -= fighter.gravity.y;
    }
    if (fighter.IsLanding() && fighter.sequence < 2) {
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        fighter.SetSequence(2);
        return;
    }
    if (FinishWakeup(fighter)) {
        return;
    }
    if (fighter.sequence == 2 && fighter.frame == 2 && !fighter.frame_time) {
        FaceAfterWakeup(fighter);
    }
    if (!fighter.sequence && fighter.frame == 5 && !fighter.frame_time) {
        fighter.speed.y = 4.8f;
        fighter.speed.x = speed;
        fighter.gravity.y = 0.4f;
    }
}

// Escaping from guard changes both the initial speed and the minimum run.
// Only an ordinary dash may go straight into either forward jump.
__forceinline void ForwardDash(Aya& fighter, bool escape) {
    fighter.CheckLedge();
    fighter.preserve_speed = true;
    if (!escape && fighter.speed.x > 10) {
        fighter.speed.x -= 0.5f;
        if (fighter.speed.x < 10) {
            fighter.speed.x = 10;
        }
    }
    fighter.Advance();
    if (fighter.sequence == 1) {
        DashDust(fighter, false);
        if (!escape && fighter.input.vertical < 0) {
            if (fighter.direction * fighter.input.horizontal > 0) {
                fighter.SetAction(212);
            } else {
                fighter.SetAction(211);
            }
            return;
        }
        ++fighter.action_data[0];
        if ((fighter.direction * fighter.input.horizontal <= 0 &&
             fighter.action_data[0] > (escape ? 15 : 5)) || fighter.action_data[0] > 45) {
            fighter.SetAction(Character::kDashStop);
            return;
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetHorizontalSpeed(escape ? 7.0f : 18.5f);
        DashBurst(fighter, 80, 80);
    }
}

__forceinline void BackDash(Aya& fighter, float lift) {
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
    if (EnteredSequence(fighter, 1) && !fighter.action_data[0]) {
        fighter.action_data[0] = 1;
        fighter.SetHorizontalSpeed(-17);
        fighter.speed.y = lift;
        fighter.gravity.y = 0.75f;
        BackDashBurst(fighter, 80);
    }
}

__forceinline void AirDash(Aya& fighter, bool back, bool escape) {
    if (EndAirDash(fighter)) {
        return;
    }
    if (fighter.sequence == (back && escape ? 2 : 1)) {
        DashDust(fighter, back);
    }
    if (fighter.Advance() && escape) {
        fighter.SetAction(Character::kFalling);
    }
    if ((escape && EnteredSequence(fighter, 1)) ||
        (!escape && !fighter.sequence && fighter.frame == (back ? 3 : 2) && !fighter.frame_time)) {
        if (!back) {
            fighter.action_data[0] = 0;
        }
        fighter.SetHorizontalSpeed(back ? -12 : 12);
        fighter.speed.y = 4;
        fighter.gravity.y = 0.45f;
        if (back) {
            BackDashBurst(fighter, 120);
        } else {
            DashBurst(fighter, 80, 110);
        }
    }
    if (!(back && escape) && EnteredSequence(fighter, 2)) {
        fighter.TurnKeepingSpeed();
    }
}

__forceinline void AccelerateFlight(Aya& fighter) {
    fighter.action_values[0] += 0.3f;
    if (fighter.action_values[0] > 12) {
        fighter.action_values[0] = 12;
    }
}

__forceinline bool CheckJumpLanding(Aya& fighter) {
    if (!fighter.sequence) {
        fighter.CheckLedge();
    }
    return fighter.IsLanding();
}

__forceinline void FirstStrike(Aya& fighter, short action) {
    if (InterruptGroundAttack(fighter, false)) {
        return;
    }
    if (fighter.preserve_speed) {
        BrakeSlide(fighter, 0.5f);
    }
    AdvanceOrIdle(fighter);
    if (action == 301 || action == 321) {
        if (EnteredFrame(fighter, 3)) {
            fighter.speed.x = 10;
            fighter.PlayCommonSound(28);
            fighter.preserve_speed = false;
        }
        if (fighter.frame > 3) {
            BrakeForward(fighter, 1);
        }
    } else if (EnteredFrame(fighter, 2)) {
        fighter.PlayCommonSound(27);
        fighter.preserve_speed = false;
    }
}

__forceinline void Lunge(Aya& fighter, short frame, float speed) {
    if (fighter.speed.x > 0) {
        fighter.speed.x -= 1.5f;
    }
    if (fighter.speed.x < 0) {
        fighter.speed.x = 0;
    }
    if (EnteredFrame(fighter, frame)) {
        fighter.speed.x = speed;
    }
}

} // namespace

void Aya::Update() {
    using namespace action_update;
    using namespace aya_update;

    center_x = 0;
    center_y = 101;
    GuardEffect(*this, 57, 94, 60, 100);
    if (speed_boost_time > 0) {
        card_gain_scale = 0;
        horizontal_scale = 2;
        --speed_boost_time;
    }
    if (crosswind_time > 0) {
        card_gain_scale = 0;
        --crosswind_time;
        if (hp <= 0 || opponent->hp <= 0) {
            crosswind_time = 0;
        }
    }
    if (skill_105_locked && position.y <= GroundHeight() &&
        !(attack_frame->frame_flags & CharacterFrameData::kAirborne) &&
        (action <= 524 || action >= 530)) {
        skill_105_locked = 0;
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
        SetHorizontalSpeed(5.5f);
        break;
    case kWalkBack:
        CheckLedge();
        SetHorizontalSpeed(-5.5f);
        break;
    case kJump:
        JumpFromFrame(*this, 0);
        return;
    case kJumpForward:
        JumpFromFrame(*this, 8);
        return;
    case kJumpBack:
        JumpFromFrame(*this, -8);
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
        Wakeup(*this, 15);
        return;
    case 198:
        Wakeup(*this, -15);
        return;
    case kLastWakeup:
        CheckLedge();
        if (EnteredFrame(*this, 5)) {
            Spawn(990, position.x, position.y, direction, 1, 0, 0);
        }
        if (!FinishWakeup(*this)) {
            if (!sequence && frame == 17 && !frame_time) {
                FaceAfterWakeup(*this);
            }
        }
        return;

    // Dashes and jumps
    case kDashForward:
        ForwardDash(*this, false);
        return;
    case kDashBack:
        BackDash(*this, 3.5f);
        return;
    case kAirDashForward:
        AirDash(*this, false, false);
        return;
    case kAirDashBack:
        AirDash(*this, true, false);
        return;
    case kDashStop:
        CheckLedge();
        speed.x -= 1.5f;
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
        if (CheckJumpLanding(*this)) {
            Land(*this);
            return;
        }
        HighJump(*this, 0, 22.5f, 0.85f);
        return;
    case kJumpCancelForward:
    case 221:
        if (CheckJumpLanding(*this)) {
            Land(*this);
            return;
        }
        HighJump(*this, 10, 18, 0.85f);
        return;
    case kJumpCancelBack:
    case kEscapeDownBack:
        if (CheckJumpLanding(*this)) {
            Land(*this);
            return;
        }
        HighJump(*this, -10, 18, 0.85f);
        return;
    case 211:
        if (CheckJumpLanding(*this)) {
            Land(*this);
            return;
        }
        HighJump(*this, 3, 22.5f, 0.85f);
        return;
    case 212:
        if (CheckJumpLanding(*this)) {
            Land(*this);
            return;
        }
        HighJump(*this, 12, 18, 0.85f);
        return;

    // Flight and guard escapes
    case kFlight:
        if (Advance()) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 6)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            PlayCommonSound(31);
        }
        flight_update::ReadDirection(*this);
        if (sequence == 5 || sequence == 6) {
            speed.y -= gravity.y;
        }
        if (sequence > 0 && sequence < 5) {
            flight_update::Steer(*this, 1, 2);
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
            speed.y = 0;
            gravity.y = 0;
            if (sequence < 5) {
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
        action_data[1] = static_cast<short>(Atan2(
            opponent->position.y + 100 - position.y,
            (opponent->position.x - position.x) * direction));
        if (sequence == 5 || sequence == 6) {
            speed.y -= gravity.y;
        }
        if (sequence > 0 && sequence < 5) {
            flight_update::Steer(*this, 0.5f, 1);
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
        if (CheckJumpLanding(*this)) {
            Land(*this);
        } else {
            HighJump(*this, 0, 22.5f, 0.85f);
        }
        return;
    case kEscapeForward:
        ForwardDash(*this, true);
        return;
    case kEscapeBack:
        BackDash(*this, 4);
        return;
    case kEscapeAirBack:
        AirDash(*this, true, true);
        return;
    case kEscapeAirForward:
        AirDash(*this, false, true);
        return;

    // Ground attacks, aerial attacks and their follow-ups
    case 300:
    case 330:
        FirstStrike(*this, 300);
        return;
    case 301:
        FirstStrike(*this, 301);
        return;
    case 302:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame < 4 && !input.buttons[0]) {
            charging = false;
        }
        if (sequence == 0) {
            Lunge(*this, 4, 15.5f);
        }
        if (sequence == 1) {
            Lunge(*this, 1, 17.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 4) && charging == 1) {
                CreateEffect(62, position.x + 7 * direction, position.y + 180, direction, 1);
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 6)) {
                PlayCommonSound(29);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 3)) {
            PlayCommonSound(29);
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
            PlayCommonSound(27);
        }
        return;
    case 304:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame < 4 && !input.buttons[0]) {
            charging = false;
        }
        if (Advance()) {
            SetAction(kCrouching);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kCrouching);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 3)) {
                if (charging == 1) {
                    NextSequence();
                    CreateEffect(62, position.x + 64 * direction, position.y + 108, direction, 1);
                    return;
                }
                speed.x = 10;
                PlayCommonSound(29);
            }
            if (EnteredFrame(*this, 5)) {
                speed.x = 5;
            }
            if (frame >= 5) {
                BrakeForward(*this, 0.75f);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                speed.x = 15;
                PlayCommonSound(29);
            }
            if (EnteredFrame(*this, 3)) {
                speed.x = 10;
            }
            if (frame >= 3) {
                BrakeForward(*this, 0.75f);
            }
        }
        return;
    case 305:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        BrakeForward(*this, 0.75f);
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
        if (EnteredFrame(*this, 2)) {
            PlayCommonSound(28);
        }
        return;
    case 307:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (frame > 2 && frame < 8) {
            SetVelocity(-20, action_values[0]);
            action_values[0] -= 1.5f;
            if (action_values[0] < 6) {
                // The clamp writes slot four, leaving the speed in slot zero untouched.
                action_values[4] = 6;
            }
        }
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(29);
        }
        if (EnteredFrame(*this, 8)) {
            gravity.y = 0.6f;
        }
        return;
    case 308:
        if (sequence == 2) {
            CheckLedge();
        }
        if (IsLanding() && sequence < 2) {
            SetSequence(2);
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 4)) {
            PlayCharacterSound(14);
            speed.x = 6;
            speed.y = -18;
        }
        return;
    case 309:
        if (sequence == 0) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Land(*this);
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 3)) {
                PlayCommonSound(29);
                speed.y = 7.5f;
                gravity.y = 0.75f;
            }
            if (EnteredFrame(*this, 7)) {
                gravity.y = 0.5f;
            }
        }
        return;
    case 310:
        RenewContact(*this);
        if (sequence == 1) {
            if (sequence_time == 0) {
                speed.x = 15;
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
            if (position.y + speed.y <= GroundHeight() &&
                speed.y < 0) {
                speed.y = 0;
                position.y = GroundHeight();
                SetAction(kFalling);
                return;
            }
        }
        AdvanceOrFall(*this);
        return;
    case 320:
        FirstStrike(*this, 320);
        return;
    case 321:
        FirstStrike(*this, 321);
        return;
    case 322:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (!sequence) {
            Lunge(*this, 4, 15.5f);
            if (EnteredFrame(*this, 6)) {
                PlayCommonSound(29);
            }
        }
        AdvanceOrIdle(*this);
        return;

    // Wind shots
    case 400:
        WindShot(*this, kStraight, false);
        return;
    case 401:
        WindShot(*this, kRising, false);
        return;
    case 402:
        CheckLedge();
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (EnteredFrame(*this, 4)) {
            PlayCharacterSound(1);
            GainCardGauge(30);
            collision = kHitContact;
            SpendSpirit(200, 45);
            float args[3] = {0, 20, 0};
            Spawn(807, position.x + 100 * direction, position.y + 70, direction, 1, args, 3);
        }
        return;
    case 404:
        WindShot(*this, kStraight, true);
        return;
    case 406:
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2 && !input.buttons[1]) {
            charging = false;
        }
        if ((sequence == 0 && frame > 6) || (sequence == 1 && frame > 4)) {
            speed.y -= gravity.y;
        }
        if (IsLanding() && sequence < 2) {
            SetSequence(2);
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceWindShot(*this, kDescending, true);
        return;
    case 408:
        CheckLedge();
        BrakeForward(*this, 0.5f);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 6)) {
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
        TurnGust(*this, false, false);
        return;
    case 411:
        if (!StartCurve(*this, false)) {
            return;
        }
        if (!sequence && EnteredFrame(*this, 4)) {
            StraightGust(*this);
        }
        if (sequence == 1 && EnteredFrame(*this, 3)) {
            StraightGust(*this);
        }
        return;
    case 412:
        TurnGust(*this, false, true);
        return;
    case 414:
        TurnGust(*this, true, false);
        return;
    case 415:
        if (StartCurve(*this, true) && EnteredFrame(*this, 6)) {
            StraightGust(*this);
        }
        return;
    case 416:
        TurnGust(*this, true, true);
        return;
    case 418:
        if ((sequence == 0 && frame <= 2) || sequence == 2) {
            CheckLedge();
        }
        AdvanceOrIdle(*this);
        if (sequence < 2) {
            if (sequence == 0) {
                if (frame < 3) {
                    BrakeForward(*this, 1);
                }
                if (frame > 2 && frame < 9) {
                    SetVelocity(-20, action_values[0]);
                    action_values[0] -= 1.5f;
                    if (action_values[0] < 6) {
                        action_values[4] = 6;
                    }
                }
                if (EnteredFrame(*this, 4)) {
                    PlayCommonSound(29);
                }
                if (EnteredFrame(*this, 9)) {
                    gravity.y = 0.5f;
                }
            }
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                position.y = GroundHeight();
                speed.y = 0;
            }
        }
        if (sequence == 2) {
            BrakeForward(*this, 2);
        }
        return;

    // Skills
    case 500:
        CheckLedge();
        skill_index = 0;
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence && EnteredFrame(*this, 4)) {
            PlayCharacterSound(4);
            collision = kHitContact;
            PayForSkill(*this);
            float args[3] = {0, 25, 0};
            if (skill_levels[0] >= 2) {
                args[2] = 4;
            }
            if (skill_levels[0] >= 3) {
                args[2] = 5;
            }
            Spawn(810, position.x + 60 * direction, position.y, direction, 1, args, 3);
        }
        return;
    case 502:
        if (sequence == 1) {
            CheckLedge();
        }
        skill_index = 0;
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
            SetAction(kFalling);
            return;
        }
        if (sequence == 0 && EnteredFrame(*this, 4)) {
            PlayCharacterSound(4);
            collision = kHitContact;
            PayForSkill(*this);
            speed.x = -4;
            speed.y = 6;
            gravity.y = 0.5f;
            float args[3] = {60, 20, 1};
            Spawn(810, position.x + 53 * direction, position.y + 76, direction, 1, args, 3);
        }
        return;
    case 505:
        SpiralWind(*this, false, false);
        return;
    case 506:
        SpiralWind(*this, false, true);
        return;
    case 507:
        if (StartSpiral(*this, true) && !sequence) {
            if (EnteredFrame(*this, 4)) {
                EmitSpiral(*this, true, false);
            }
            if (EnteredFrame(*this, 8)) {
                gravity.y = 0.5f;
            }
        }
        return;
    case 508:
        SpiralWind(*this, true, true);
        return;
    case 510:
        WindColumn(*this, false);
        return;
    case 511:
        WindColumn(*this, true);
        return;
    case 520:
        WindRush(*this, false, false);
        return;
    case 521:
        WindRush(*this, false, true);
        return;
    case 522:
        WindRush(*this, true, false);
        return;
    case 523:
        WindRush(*this, true, true);
        return;
    case 525:
        if (!sequence || sequence == 3 || sequence == 4) {
            CheckLedge();
        }
        skill_index = 5;
        if (sequence == 1) {
            if (collision && collision != kParried) {
                NextSequence();
                return;
            }
            if (sequence_time >= 30) {
                SetSequence(3);
                speed.x *= 0.5f;
                return;
            }
            if (sequence_time >= 20 && AttackHeld(*this)) {
                Redirect(*this, false, false);
                return;
            }
        }
        if (sequence == 2) {
            if (sequence_time >= 20) {
                NextSequence();
                return;
            }
            if (AttackHeld(*this)) {
                Redirect(*this, false, false);
                return;
            }
        }
        AdvanceChain(*this, false, false);
        return;
    case 526:
        StartChain(*this, false, true);
        return;
    case 527:
        StartChain(*this, true, false);
        return;
    case 528:
        StartChain(*this, true, true);
        return;
    case 529:
        ContinueChain(*this);
        return;
    case 530:
        ReverseGust(*this, false, false);
        return;
    case 531:
        ReverseGust(*this, false, true);
        return;
    case 532:
        ReverseGust(*this, true, false);
        return;
    case 533:
        ReverseGust(*this, true, true);
        return;
    case 540:
        Updraft(*this);
        return;
    case 545:
        Dive(*this, false);
        return;
    case 546:
        Dive(*this, true);
        return;
    case 550:
        if (!StartVault(*this, false, false)) {
            return;
        }
        if (sequence == 4 && collision == kBlocked && sequence_time >= 7) {
            NextSequence();
            Rebound(*this);
            return;
        }
        FinishVault(*this, false, false);
        return;
    case 551:
        Vault(*this, false, true);
        return;
    case 552:
        Vault(*this, true, false);
        return;
    case 553:
        Vault(*this, true, true);
        return;
    case 554:
        VaultFollowUp(*this);
        return;
    case 560:
        CallFlock(*this, false, false);
        return;
    case 561:
        CallFlock(*this, false, true);
        return;
    case 562:
        CallFlock(*this, true, false);
        return;
    case 563:
        CallFlock(*this, true, true);
        return;
    case 565:
        ReleaseFlurry(*this, false);
        return;
    case 567:
        ReleaseFlurry(*this, true);
        return;
    case 570:
        StoreFeathers(*this);
        return;
    case 571:
        ReleaseFeathers(*this, false);
        return;
    case 573:
        ReleaseFeathers(*this, true);
        return;

    case 600:
        WindSpell(*this, 850);
        return;
    case 601:
        WindSpell(*this, 851);
        return;
    case 602:
        WindSpell(*this, 852);
        return;
    case 603:
        RisingColumn(*this);
        return;
    case 604:
        GustFan(*this);
        return;
    case 605:
        WindSpell(*this, 855);
        return;
    case 606:
        ClimbingSpell(*this);
        return;
    case 607:
        FeatherSpell(*this, false, true);
        return;
    case 657:
        FeatherSpell(*this, true, true);
        return;
    case 608:
        FallingFlock(*this, false);
        return;
    case 658:
        FallingFlock(*this, true);
        return;
    case 611:
        FeatherSpell(*this, false, false);
        return;
    case 612:
        SpellRush(*this, false);
        return;
    case 661:
        FeatherSpell(*this, true, false);
        return;
    case 662:
        SpellRush(*this, true);
        return;
    case 695:
        SystemCard(*this, 7);
        return;
    case 696:
        CheckLedge();
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 3)) {
            PlayCommonSound(29);
        }
        return;

    case 710:
        StoryDash(*this);
        return;
    case 720:
        StoryRings(*this, false);
        return;
    case 721:
        StoryRings(*this, true);
        return;
    case 730:
        StoryWind(*this);
        return;
    case 740:
        StoryStorm(*this);
        return;
    case 770:
        story::ShowCard(*this);
        return;
    case 791:
        TurnEntrance(*this);
        return;
    case 795:
        story::Fall(*this, true);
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
