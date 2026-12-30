#include "fighters/reimu.h"

#include "battle/environment.h"
#include "battle/hit_update.h"
#include "core/math.h"
#include "core/random.h"
#include "core/sound.h"
#include "fighters/action_update.h"
#include "fighters/flight_update.h"
#include "fighters/spell_update.h"
#include "fighters/story_defense.h"
#include "fighters/story_motion.h"
#include "fighters/story_update.h"

#include <math.h>

#pragma inline_depth(0)
#include "fighters/reimu_shots.h"
#include "fighters/reimu_skills.h"
#include "fighters/reimu_spells.h"
#include "fighters/reimu_story.h"

namespace {

using namespace action_update;
using namespace hit_update;

__forceinline void StoryDefense(Reimu& fighter) {
    if (fighter.cards >= 1) {
        switch (fighter.hand[0].id) {
        case 0:
        case 1:
        case 2:
        case 3:
            story::ApplyArmor(fighter, 0.25f, 2, 3, 8);
            break;
        case 4:
        case 5:
        case 6:
        case 7:
            story::ApplyArmor(fighter, 0.25f, 1, 6, 6);
            break;
        case 8:
        case 9:
        case 10:
        case 11:
            story::ApplyArmor(fighter, 0.25f, 1, 3, 12);
            break;
        case 12:
        case 13:
        case 14:
        case 15:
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
                case 12:
                case 13:
                case 14:
                case 15:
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

// Only the first launch in a round creates the detached ornament.
__forceinline void HitEffect(Reimu& fighter) {
    if (!fighter.entrance_effect_spawned) {
        fighter.entrance_effect_spawned = 1;
        fighter.Spawn(951, fighter.position.x, fighter.position.y, fighter.direction, 1, 0, 0);
    }
}

__forceinline void Backstep(Reimu& fighter, bool escape) {
    if (fighter.sequence == 0 || fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        fighter.speed.y -= 0.5f;
    }
    if (fighter.sequence == 3) {
        fighter.speed.x += escape ? 2.0f : 3.0f;
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
    }
    if (!fighter.IsGrounded()) {
        DashDust(fighter, true);
    }
}

__forceinline void FinishBackstep(Reimu& fighter, bool escape) {
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        fighter.speed.x = 0;
        return;
    }
    if (EnteredSequence(fighter, 1) && (!escape || !fighter.action_data[0])) {
        if (escape) {
            fighter.action_data[0] = 1;
        }
        fighter.SetHorizontalSpeed(-14);
        fighter.speed.y = 4;
        BackDashBurst(fighter, 80);
    }
}

__forceinline void RisingJump(Reimu& fighter, float x, float y, bool change_at_apex) {
    if (fighter.IsGrounded() || fighter.speed.y > 0) {
        fighter.graze_time = 2;
    }
    if (fighter.sequence > 0) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.speed.y < -20) {
            fighter.speed.y = -20;
        }
    }
    if (fighter.sequence == 1 && fighter.sequence_time % 5 == 0) {
        fighter.CreateEffect(123, fighter.position.x + 50 - RandomU32() % 100,
                             fighter.position.y + RandomU32() % 200, fighter.direction, 1);
    }
    if (change_at_apex && fighter.sequence == 1 && fighter.speed.y < 4) {
        fighter.SetSequence(2);
    }
    fighter.Advance();
    if (EnteredSequence(fighter, 1)) {
        fighter.SetHorizontalSpeed(x);
        fighter.speed.y = y;
        fighter.gravity.y = 0.65f;
        fighter.preserve_speed = false;
        fighter.CreateEffect(63, fighter.position.x, fighter.position.y, fighter.direction, 1);
    }
}

__forceinline void LandAndRecover(Reimu& fighter, short sequence) {
    fighter.Stop();
    fighter.position.y = fighter.GroundHeight();
    fighter.SetSequence(sequence);
}

__forceinline void LandFromDash(Reimu& fighter) {
    fighter.Stop();
    fighter.position.y = fighter.GroundHeight();
    fighter.SetAction(Character::kLand);
}

__forceinline void AirDash(Reimu& fighter, bool back) {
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

__forceinline void AccelerateFlight(Reimu& fighter) {
    fighter.action_values[0] += 0.3f;
    if (fighter.action_values[0] > 10) {
        fighter.action_values[0] = 10;
    }
}

__forceinline void ForwardStrike(Reimu& fighter) {
    fighter.PlayCommonSound(28);
    float parameters[] = {0, 0, 1};
    fighter.Spawn(848, fighter.position.x + fighter.direction * 130, fighter.position.y + 80,
                  fighter.direction, 1, parameters, 3);
}

__forceinline void StandingStrike(Reimu& fighter) {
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

} // namespace

void Reimu::Update() {
    using namespace reimu_update;
    using namespace action_update;
    using namespace hit_update;

    center_x = 0;
    center_y = 85;
    if (control_mode == kStoryOpponent) {
        StoryDefense(*this);
    }
    GuardEffect(*this, 57, 94, 60, 100);
    if (skill_106_active && position.y <= GroundHeight() &&
        !(attack_frame->frame_flags & CharacterFrameData::kAirborne) &&
        !(action > 544 && action < 550)) {
        skill_106_active = false;
    }

    // Fantasy Nature counts at most one contact per strike. Reaching seven
    // only launches the finisher once Reimu has returned to a basic action.
    if (fantasy_time > 0) {
        if (hp <= 0 || opponent->hp <= 0) {
            fantasy_time = 0;
        }
        if (!fantasy_hit_locked && (collision == kHitContact || collision == kArmoredHit)) {
            if (fantasy_hits == 6 && round_score && opponent->round_score &&
                opponent->hp > 0 && hp > 0) {
                PlayStageTrack("data/bgm/st99.ogg");
            }
            ++fantasy_hits;
            fantasy_hit_locked = 1;
        }
        if (fantasy_hits >= 7 && action <= kLand) {
            SetAction(669);
            return;
        }
        --fantasy_time;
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
        Jump(*this, 0, 15, 0.55f);
        return;
    case kJumpForward:
        Jump(*this, 4, 15, 0.55f);
        return;
    case kJumpBack:
        Jump(*this, -4, 15, 0.55f);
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

    // Hit reactions
    case 71:
        if (EnteredSequence(*this, 1)) {
            HitEffect(*this);
        }
        if (PastApex(*this)) {
            return;
        }
        speed.y -= gravity.y;
        if (speed.y > 0) {
            speed.y -= gravity.y;
        }
        if (IsLanding()) {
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
        if (PastApex(*this)) {
            return;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            KnockDown(*this, true, 2);
            return;
        }
        HitWall(*this, 1, false);
        Advance();
        return;
    case 73:
        if (IsLanding()) {
            KnockDown(*this, true, 5);
            return;
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            HitEffect(*this);
            if (speed.y != 0) {
                SelectAirSequence(*this);
                return;
            }
        }
        UpdateSpinTimer(*this);
        return;
    case 74:
        if (EnteredSequence(*this, 1)) {
            HitEffect(*this);
        }
        if (PastApex(*this)) {
            return;
        }
        if (WallDirection() && (speed.x <= -25 || weather_bounce)) {
            ShortenBounceWeather(*this);
            SetAction(76);
            return;
        }
        if (WallDirection() && speed.x <= -15) {
            SetAction(78);
            return;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            KnockDown(*this, true, 2);
            return;
        }
        Advance();
        return;
    case 75:
        if (IsLanding()) {
            KnockDown(*this, true, 5);
            return;
        }
        if (WallDirection() && (speed.x <= -25 || weather_bounce)) {
            ShortenBounceWeather(*this);
            SetAction(76);
            return;
        }
        if (WallDirection() && speed.x <= -15) {
            SetAction(78);
            return;
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            HitEffect(*this);
            if (speed.y != 0) {
                SelectAirSequence(*this);
                return;
            }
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
            HitEffect(*this);
        }
        return;
    case 77:
        rotation.z -= 30;
        speed.y -= gravity.y;
        if (IsLanding()) {
            if (weather_bounce) {
                ShortenBounceWeather(*this);
                PlayCommonSound(22);
                SaveImpact(*this);
                position.y = GroundHeight();
                SetAction(89);
                rotation.z = 0;
                ShakeCamera(4);
                Reset();
            } else {
                LandSpin(*this, true);
            }
            return;
        }
        if (EnteredSequence(*this, 1)) {
            HitEffect(*this);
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
            HitEffect(*this);
        }
        return;
    case 88:
        if (IsLanding()) {
            SaveImpact(*this);
            position.y = GroundHeight();
            SetAction(89);
            ShakeCamera(5);
            PlayCommonSound(22);
            return;
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            HitEffect(*this);
            if (speed.y != 0) {
                SelectAirSequence(*this);
                return;
            }
        }
        UpdateSpinTimer(*this);
        return;
    case 89:
        if (sequence > 0) {
            rotation.z -= 40;
            speed.y -= gravity.y;
            if (IsLanding()) {
                FinishBounce(*this, 97, true);
                return;
            }
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            speed.x = action_data[0] * 0.0025f;
            speed.y = -action_data[1] * 0.0025f;
            gravity.y = 0.25f;
            center_x = 0;
            center_y = 85;
            center.x = center_x;
            center.y = center_y;
        }
        return;
    case 145:
        if (EnteredSequence(*this, 1)) {
            HitEffect(*this);
        }
        if (PastApex(*this)) {
            return;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            SaveImpact(*this);
            position.y = GroundHeight();
            SetAction(97);
            ShakeCamera(2);
            PlayCommonSound(22);
            return;
        }
        if (Advance()) {
            SetSequence(5);
        }
        return;

    case 149:
        rotation.z -= 30;
        if (speed.y > 0) {
            speed.y -= gravity.y;
        } else {
            speed.y -= gravity.y * 0.25f;
        }
        if (IsLanding()) {
            LandSpin(*this, false);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            HitEffect(*this);
        }
        Advance();
        return;

    // Wakeup
    case kFirstWakeup:
        if ((sequence == 0 && frame <= 2) || sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
        }
        if (IsLanding()) {
            position.y = GroundHeight();
            Stop();
            SetSequence(2);
            return;
        }
        if (FinishWakeup(*this)) {
            return;
        }
        if (sequence == 2 && frame == 4 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        if (sequence == 0 && frame == 3 && !frame_time) {
            speed.y = 4.5f;
            speed.x = 12.5f;
            gravity.y = 0.35f;
        }
        return;
    case 198:
        if ((sequence == 0 && frame <= 2) || sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
        }
        if (IsLanding()) {
            position.y = GroundHeight();
            Stop();
            SetSequence(2);
            return;
        }
        if (FinishWakeup(*this)) {
            return;
        }
        if (sequence == 2 && frame == 4 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        if (sequence == 0 && frame == 3 && !frame_time) {
            speed.y = 4.5f;
            speed.x = -12.5f;
            gravity.y = 0.35f;
        }
        return;
    case kLastWakeup:
        CheckLedge();
        if (FinishWakeup(*this)) {
            return;
        }
        if (sequence == 2 && frame == 2 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        return;

    // Dashes and jump cancels
    case kDashForward:
        CheckLedge();
        preserve_speed = true;
        if (speed.x > 8) {
            speed.x -= 0.5f;
            if (speed.x < 8) {
                speed.x = 8;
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
            SetHorizontalSpeed(15.5f);
            DashBurst(*this, 80, 80);
        }
        return;
    case kDashBack:
        Backstep(*this, false);
        if (IsLanding() && sequence < 3) {
            speed.y = 0;
            gravity.y = 0;
            position.y = GroundHeight();
            SetSequence(3);
            return;
        }
        FinishBackstep(*this, false);
        return;
    case kAirDashForward:
        speed.y -= gravity.y;
        if (IsLanding()) {
            LandFromDash(*this);
            return;
        }
        if (sequence == 1) {
            DashDust(*this, false);
        }
        Advance();
        if (sequence == 0 && frame == 3 && !frame_time) {
            AirDash(*this, false);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;
    case kAirDashBack:
        if (EnteredSequence(*this, 0)) {
            AirDash(*this, true);
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            LandFromDash(*this);
            return;
        }
        if (sequence == 1) {
            DashDust(*this, true);
        }
        Advance();
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;
    case kDashStop:
        CheckLedge();
        BrakeSlide(*this, 0.75f);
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
        RisingJump(*this, 0, 20, true);
        return;
    case kJumpCancelForward:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 8, 17.5f, 0.65f);
        return;
    case kJumpCancelBack:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, -8, 17.5f, 0.65f);
        return;
    case 211:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        RisingJump(*this, 3, 20, false);
        return;
    case 212:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 9, 15, 0.65f, false);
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
            flight_update::Steer(*this, 1, 3);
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
            if (sequence < 5) {
                Reset();
                SetAction(215);
                return;
            }
            SetAction(kLand);
            Stop();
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
            flight_update::Steer(*this, 0.7f, 2.8f);
            AccelerateFlight(*this);
            if (weather == kFreeGuardEscape) {
                SpendSpirit(5, 1);
            } else {
                SpendSpirit(15, 60);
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
    case kEscapeDown:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        RisingJump(*this, 0, 20, true);
        return;
    case 221:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        RisingJump(*this, 8, 17.5f, true);
        return;
    case kEscapeDownBack:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        RisingJump(*this, -8, 17.5f, true);
        return;
    case kEscapeForward:
        CheckLedge();
        preserve_speed = true;
        Advance();
        if (sequence == 1) {
            DashDust(*this, false);
            ++action_data[0];
            if ((direction * input.horizontal <= 0 && action_data[0] > 12) ||
                action_data[0] > 45) {
                SetAction(kDashStop);
                return;
            }
        }
        if (sequence == 0 && frame == 3 && !frame_time) {
            SetHorizontalSpeed(7.5f);
            ++action_data[0];
            DashBurst(*this, 80, 80);
        }
        return;
    case kEscapeBack:
        Backstep(*this, true);
        if (IsLanding() && sequence < 3) {
            speed.y = 0;
            position.y = GroundHeight();
            SetSequence(3);
            return;
        }
        FinishBackstep(*this, true);
        return;
    case kEscapeAirBack:
        if (sequence >= 1) {
            speed.y -= gravity.y;
        }
        if (IsLanding()) {
            LandFromDash(*this);
            return;
        }
        if (sequence == 2) {
            DashDust(*this, true);
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            AirDash(*this, true);
        }
        return;
    case kEscapeAirForward:
        speed.y -= gravity.y;
        if (IsLanding()) {
            LandFromDash(*this);
            return;
        }
        if (sequence == 2) {
            DashDust(*this, false);
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            AirDash(*this, false);
        }
        if (EnteredSequence(*this, 3)) {
            TurnKeepingSpeed();
        }
        return;

    // Strikes
    case 300:
    case 330:
        StandingStrike(*this);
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
        if (EnteredFrame(*this, 4)) {
            PlayCommonSound(27);
            speed.x = 5;
            preserve_speed = false;
        }
        return;
    case 302:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame < 4 && !input.buttons[0]) {
            charging = 0;
        }
        if (speed.x > 0) {
            speed.x -= 1.5f;
        }
        if (speed.x < 0) {
            speed.x = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
        }
        if (!sequence) {
            if (EnteredFrame(*this, 3)) {
                if (charging == 1) {
                    NextSequence();
                    CreateEffect(62, position.x + direction * 40, position.y + 70, direction, 1);
                    return;
                }
                speed.x = 20;
            }
            if (EnteredFrame(*this, 4)) {
                ForwardStrike(*this);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                speed.x = 20;
            }
            if (EnteredFrame(*this, 1)) {
                ForwardStrike(*this);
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
        if (!frame_time && frame < 12) {
            collision = kNoContact;
        }
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(27);
        }
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(27);
        }
        if (EnteredFrame(*this, 7)) {
            PlayCommonSound(27);
        }
        if (EnteredFrame(*this, 9)) {
            PlayCommonSound(27);
        }
        return;
    case 304:
        if (sequence == 0 || sequence == 2 || sequence == 5 || sequence == 6) {
            CheckLedge();
        }
        if (!input.buttons[0]) {
            charging = 0;
        }
        if (sequence == 1) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                speed.y = 0;
                gravity.y = 0;
                position.y = GroundHeight();
                SetSequence(2);
            }
        }
        if (sequence == 2) {
            BrakeForward(*this, 1.5f);
        }
        if (sequence == 4) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                speed.y = 0;
                position.y = GroundHeight();
                SetSequence(5);
                PlayCommonSound(29);
            }
        }
        if (sequence == 5 && sequence_time >= 12) {
            NextSequence();
            return;
        }
        if (sequence == 6) {
            BrakeSlide(*this, 1);
        }
        if (speed.x > 14) {
            speed.x -= 0.5f;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            if (charging == 1) {
                SetSequence(3);
                CreateEffect(62, position.x + 0, position.y + 50, direction, 1);
                return;
            }
            preserve_speed = false;
            PlayCommonSound(28);
            speed.x = 10;
            speed.y = 12;
            gravity.y = 0.75f;
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kIdle);
            return;
        }
        if (EnteredSequence(*this, 4)) {
            speed.x = 18;
            speed.y = 5;
            gravity.y = 1;
        }
        return;
    case 305:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame > 4 && speed.x > 0) {
            speed.x -= 1;
        }
        if (speed.x < 0) {
            speed.x = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            speed.x = 10;
        }
        if (EnteredFrame(*this, 4)) {
            PlayCommonSound(27);
        }
        return;
    case 306:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (!sequence && frame == 2 && !frame_time) {
            PlayCommonSound(27);
            float parameters[] = {0, 0, 3};
            Spawn(848, position.x + direction * 150, position.y + 65, direction, 1, parameters, 3);
        }
        return;
    case 307:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        if (frame > 2) {
            speed.x -= 0.5f;
            if (speed.x < 6) {
                speed.x = 6;
            }
        }
        AdvanceOrFall(*this);
        if (EnteredFrame(*this, 2)) {
            PlayCommonSound(29);
            speed.x = 15;
            speed.y = 5;
            gravity.y = 0.35f;
        }
        return;
    case 308:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredFrame(*this, 4)) {
            PlayCommonSound(29);
            float parameters[] = {0, 0, 5};
            Spawn(848, position.x, position.y, direction, 1, parameters, 3);
        }
        if (sequence == 1 && sequence_time > 10) {
            NextSequence();
        }
        return;
    case 309:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredFrame(*this, 2)) {
            PlayCommonSound(29);
            speed.x = 5;
            speed.y = 15;
            gravity.y = 0.9f;
        }
        return;
    case 310:
        RenewContact(*this);
        if (sequence == 1) {
            speed.y -= gravity.y * 0.5f;
            rotation.z += 40;
            if (sequence_time % 15 == 0) {
                PlayCommonSound(27);
            }
            if (IsLanding()) {
                speed.y = 0;
                position.y = GroundHeight();
                NextSequence();
                rotation.z = 0;
                return;
            }
        }
        if (sequence == 2) {
            BrakeForward(*this, 1);
        }
        AdvanceOrIdle(*this);
        return;
    // Keep this call in action order. VC8 shares the body with 300/330
    // and folds the last sound and slide reset into the end of 321.
    case 320:
        StandingStrike(*this);
        return;
    case 321:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (frame > 1) {
            BrakeForward(*this, 2);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 2)) {
            speed.x = 0;
            PlayCommonSound(28);
            preserve_speed = false;
        }
        return;
    case 322:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (speed.x > 0) {
            speed.x -= 0.75f;
        }
        if (speed.x < 0) {
            speed.x = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
        }
        if (!sequence) {
            if (EnteredFrame(*this, 3)) {
                speed.x = 17.5f;
            }
            if (EnteredFrame(*this, 5)) {
                PlayCommonSound(28);
            }
        }
        return;

    // Ranged attacks
    case 400:
        AmuletVolley<kStanding>(*this, 114, 96);
        return;
    case 401:
        AmuletVolley<kUpward>(*this, 90, 158);
        return;
    case 402:
        LowShot(*this);
        return;
    case 404:
        AmuletVolley<kAir>(*this, 83, 117);
        return;
    case 406:
        AmuletVolley<kDownward>(*this, 67, 75);
        return;
    case 408:
        if (sequence == 1 || sequence == 2) {
            CheckLedge();
        }
        if (!sequence && frame == 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                gravity.y = 0;
                speed.y = 0;
                NextSequence();
                PlayCommonSound(29);
            }
        }
        if (sequence == 1 && sequence_time > 10) {
            NextSequence();
        }
        if (sequence == 2) {
            BrakeForward(*this, 1);
        }
        AdvanceOrIdle(*this);
        if (!sequence && frame == 2 && !frame_time) {
            speed.y = 3.5f;
            gravity.y = 0.75f;
        }
        if (EnteredSequence(*this, 1)) {
            PlayCommonSound(28);
        }
        return;
    case 410:
        CheckLedge();
        AdvanceOrbShot(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6) && charging) {
                CreateEffect(62, position.x + direction * 67, position.y + 57, direction, 1);
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 8)) {
                FireOrb<kStanding, false>(*this);
            }
        }
        if (sequence == 1 && sequence_time >= 25) {
            NextSequence();
            return;
        }
        if (sequence == 2 && EnteredFrame(*this, 2)) {
            FireOrb<kStanding, true>(*this);
        }
        return;
    case 412:
        CheckLedge();
        if (!input.buttons[2]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 3)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence && frame == 5 && !frame_time) {
            SpendSpirit(200, 60);
            collision = kHitContact;
            GainCardGauge(50);
            PlayCharacterSound(3);
            float parameters[] = {0, 0, 0};
            Spawn(808, position.x, position.y, direction, -1, parameters, 3);
            parameters[2] = 1;
            Spawn(808, position.x, position.y, direction, -1, parameters, 3);
        }
        if (sequence == 1 && sequence_time > 20) {
            NextSequence();
        }
        return;
    case 414:
        if (OrbShotLanded(*this, 8, 4)) {
            LandAndRecover(*this, 3);
            return;
        }
        AdvanceOrbShot(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4) && charging) {
                CreateEffect(62, position.x - direction * 34, position.y + 128, direction, 1);
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 5)) {
                FireOrb<kAir, false>(*this);
            }
        }
        if (sequence == 1 && sequence_time >= 25) {
            NextSequence();
            return;
        }
        if (sequence == 2 && EnteredFrame(*this, 1)) {
            FireOrb<kAir, true>(*this);
        }
        return;
    case 416:
        if (OrbShotLanded(*this, 4, 1)) {
            LandAndRecover(*this, 3);
            return;
        }
        AdvanceOrbShot(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 3) && charging) {
                CreateEffect(62, position.x + direction * 14, position.y + 197, direction, 1);
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 4)) {
                FireOrb<kDownward, false>(*this);
            }
        }
        if (sequence == 1 && sequence_time >= 25) {
            NextSequence();
            return;
        }
        if (sequence == 2 && EnteredFrame(*this, 1)) {
            FireOrb<kDownward, true>(*this);
        }
        return;
    case 418:
        if ((!sequence && frame <= 2) || sequence == 2) {
            CheckLedge();
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            position.y = GroundHeight();
            gravity.y = 0;
            speed.y = 0;
            SetSequence(2);
        }
        if (sequence == 2) {
            BrakeForward(*this, 1);
        }
        AdvanceOrIdle(*this);
        if (!sequence && frame == 3 && !frame_time) {
            speed.y = 20;
            gravity.y = 1.75f;
            PlayCommonSound(29);
        }
        return;

    // Skills
    case 500:
        ChargeFan<0, false, false>(*this);
        return;
    case 501:
        ChargeFan<0, false, true>(*this);
        return;
    case 502:
        ChargeFan<0, true, false>(*this);
        return;
    case 503:
        ChargeFan<0, true, true>(*this);
        return;
    case 505:
        ChargeFan<4, false, false>(*this);
        return;
    case 506:
        ChargeFan<4, false, true>(*this);
        return;
    case 507:
        ChargeFan<4, true, false>(*this);
        return;
    case 508:
        ChargeFan<4, true, true>(*this);
        return;
    case 510:
        ChargeFan<8, false, false>(*this);
        return;
    case 511:
        ChargeFan<8, false, true>(*this);
        return;
    case 512:
        ChargeFan<8, true, false>(*this);
        return;
    case 513:
        ChargeFan<8, true, true>(*this);
        return;

    case 520:
        SpreadSeals(*this, false, false);
        return;
    case 521:
        SpreadSeals(*this, false, true);
        return;
    case 522:
        SpreadSeals(*this, true, false);
        return;
    case 523:
        SpreadSeals(*this, true, true);
        return;
    case 525:
        CheckLedge();
        SurroundOpponent<false, false>(*this);
        return;
    case 526:
        CheckLedge();
        SurroundOpponent<false, true>(*this);
        return;
    case 527:
        if (sequence == 4) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                LandAndRecover(*this, 4);
                return;
            }
        }
        SurroundOpponent<true, false>(*this);
        return;
    case 528:
        if (sequence == 4) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                LandAndRecover(*this, 4);
                return;
            }
        }
        SurroundOpponent<true, true>(*this);
        return;
    case 530:
        PlaceBarrier(*this, false);
        return;
    case 531:
        PlaceBarrier(*this, true);
        return;
    case 540:
        DivingKick(*this);
        return;
    case 541:
        SlidingKick(*this);
        return;
    case 545:
        WarpShot(*this, false);
        return;
    case 546:
        WarpShot(*this, true);
        return;
    case 550:
    case 551:
        skill_index = 10;
        if (EnteredSequence(*this, 2)) {
            speed.x = -2;
        }
        switch (sequence) {
        case 0:
            CheckLedge();
            if (collision == kParried) {
                collision = kNoContact;
                NextSequence();
                PlayCharacterSound(18);
                return;
            }
            break;
        case 1:
            CounterRings(*this);
            break;
        case 2:
        case 3:
            speed.y -= gravity.y;
            if (IsLanding()) {
                Land(*this);
                channels.alpha = 255;
                return;
            }
            if (channels.alpha < 245) {
                channels.alpha += 10;
            } else {
                channels.alpha = 255;
            }
            break;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            speed.x = -200;
            position.y += 100;
            speed.y = 2;
            channels.alpha = 0;
            gravity.y = 0.5f;
        }
        if (!sequence && EnteredFrame(*this, 3)) {
            PayForSkill(*this);
        }
        return;

    case 560:
        RisingKick(*this, false);
        return;
    case 561:
        RisingKick(*this, true);
        return;
    case 565:
        SweepKick(*this, false);
        return;
    case 566:
        SweepKick(*this, true);
        return;
    case 570:
        AscendingOrb<false, false>(*this);
        return;
    case 571:
        AscendingOrb<false, true>(*this);
        return;
    case 572:
        AscendingOrb<true, false>(*this);
        return;
    case 573:
        AscendingOrb<true, true>(*this);
        return;

    // Spell cards
    case 600:
        CheckLedge();
        SetSpellBackground(6, 2);
        if (sequence == 1 && sequence_time > 30) {
            NextSequence();
            return;
        }
        PairedSeals<false>(*this);
        FinishSpell(*this, 30);
        CastSeal(*this, 2);
        return;
    case 650:
        if (sequence == 4) {
            CheckLedge();
        }
        SetSpellBackground(6, 2);
        if (sequence == 1 && sequence_time > 60) {
            NextSequence();
            return;
        }
        if (sequence > 1 && sequence < 4) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                SetSequence(4);
                return;
            }
        }
        PairedSeals<true>(*this);
        AdvanceOrIdle(*this);
        CastSeal(*this, 2);
        if (EnteredSequence(*this, 4)) {
            SetAction(kFalling);
        }
        return;
    case 601:
        CheckLedge();
        SetSpellBackground(6, 2);
        if (sequence == 1 && sequence_time > 60) {
            NextSequence();
            return;
        }
        OrbitingSeals(*this, false);
        FinishSpell(*this, 60);
        CastSeal(*this, 2);
        return;
    case 602:
        CheckLedge();
        SetSpellBackground(6, 2);
        if (sequence == 1 && sequence_time > 45) {
            NextSequence();
            return;
        }
        if (EnteredSequence(*this, 1) && action_data[0] < 14) {
            PlayCharacterSound(8);
            float parameters[] = {RandomU32() % 70 - 35.0f, 0,
                                  static_cast<float>(action_data[0] % 3)};
            SealObject(*this, 854, parameters);
            ++action_data[0];
        }
        AdvanceOrIdle(*this);
        CastSeal(*this, 2);
        return;
    case 604:
        CheckLedge();
        SetSpellBackground(6, 2);
        if (sequence == 2 && sequence_time >= 60) {
            NextSequence();
            return;
        }
        BarrierSpell(*this, 854);
        return;
    case 605:
        CheckLedge();
        SetSpellBackground(6, 2);
        if (sequence == 1 && sequence_time > 30) {
            NextSequence();
            return;
        }
        BarrierSpell(*this, 855);
        return;
    case 606:
        CheckLedge();
        SetSpellBackground(6, 2);
        if ((sequence == 1 && sequence_time > 90) || (sequence == 2 && sequence_time > 70)) {
            NextSequence();
            return;
        }
        BarrierSpell(*this, 856);
        return;
    case 607:
        CheckLedge();
        SetSpellBackground(6, 2);
        if (sequence == 1 && sequence_time > 100) {
            NextSequence();
            return;
        }
        SpiralSeals(*this);
        return;
    case 657:
        if (sequence == 4) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                LandAndRecover(*this, 4);
                return;
            }
        }
        SetSpellBackground(6, 2);
        if (sequence == 1 && sequence_time > 100) {
            NextSequence();
            gravity.y = 0.5f;
            return;
        }
        SpiralSeals(*this);
        return;
    case 608:
        if ((!sequence && frame <= 3) || sequence == 3) {
            CheckLedge();
        }
        SetSpellBackground(6, 2);
        if (sequence == 1 && sequence_time > 20) {
            NextSequence();
            return;
        }
        if (sequence < 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                SetSequence(3);
                return;
            }
        }
        FinishSpell(*this, 60);
        FallingSeals(*this);
        return;
    case 609:
        CheckLedge();
        SetSpellBackground(6, 2);
        if ((sequence == 1 && (sequence_time > 40 || action_data[4] == 1)) ||
            (sequence == 2 && sequence_time > 24)) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 5)) {
            float parameters[] = {0, 0, 0};
            Spawn(852, position.x + direction * 228, position.y + 93, direction, 1, parameters, 3);
            PlayCharacterSound(12);
        }
        return;
    case 610:
        CheckLedge();
        SetSpellBackground(6, 2);
        if (sequence == 1 && sequence_time > 60) {
            NextSequence();
            return;
        }
        FinishSpell(*this, 120);
        if (!sequence && EnteredFrame(*this, 7)) {
            Spawn(859, position.x + direction * 280, position.y + 93, direction, 1, 0, 0);
            PlayCharacterSound(13);
        }
        return;

    case 612:
        PhantomKick(*this);
        return;
    case 614:
        if (!sequence || sequence == 3 || sequence == 4 || sequence == 7) {
            CheckLedge();
        }
        SetSpellBackground(6, 2);
        speed.y -= gravity.y;
        if (IsLanding()) {
            if (sequence < 3) {
                Stop();
                position.y = GroundHeight();
                SetSequence(3);
                return;
            }
            if (sequence > 3 && sequence < 7) {
                Stop();
                position.y = GroundHeight();
                SetSequence(7);
                return;
            }
        }
        AdvanceOrIdle(*this);
        RepeatedKicks(*this);
        return;
    case 616:
        RidingOrb(*this);
        return;
    case 619:
        CheckLedge();
        SetSpellBackground(6, 2);
        if (sequence == 1 && sequence_time >= 20) {
            NextSequence();
            return;
        }
        if (Advance()) {
            SetAction(kIdle);
            return;
        }
        StartFantasyNature(*this);
        return;
    case 651:
        if (sequence == 4) {
            CheckLedge();
        }
        SetSpellBackground(6, 2);
        if (sequence == 1 && sequence_time > 60) {
            NextSequence();
            return;
        }
        OrbitingSeals(*this, true);
        if (sequence > 1 && sequence < 4) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                SetSequence(4);
                return;
            }
        }
        AdvanceOrIdle(*this);
        CastSeal(*this, 2);
        return;
    case 658:
        if (sequence == 3) {
            CheckLedge();
        }
        SetSpellBackground(6, 2);
        if (sequence == 1 && sequence_time > 20) {
            NextSequence();
            return;
        }
        speed.y -= gravity.y;
        if (sequence < 3 && IsLanding()) {
            position.y = GroundHeight();
            Stop();
            SetSequence(3);
            return;
        }
        AdvanceOrIdle(*this);
        FallingSeals(*this);
        return;
    case 669:
        SetSpellBackground(6, 2);
        if (sequence == 1) {
            if (sequence_time >= 240) {
                NextSequence();
                gravity.y = 0.2f;
                return;
            }
            if (sequence_time <= 180) {
                FantasyVolley(*this);
            }
        }
        if (sequence == 2 || sequence == 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                LandAndRecover(*this, 4);
                return;
            }
        }
        if (Advance()) {
            SetAction(kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            PlayCharacterSound(24);
            ShakeCamera(8);
        }
        if (!sequence && EnteredFrame(*this, 2)) {
            AdvanceWeather();
            SetTimeStop(70);
            SpellFlash(*this, 0, 120);
            fantasy_time = 0;
            fantasy_hits = 0;
            fantasy_hit_locked = 0;
        }
        return;

    case 695:
        SystemCard(*this, 6);
        return;
    case 696:
        CheckLedge();
        if (speed.x > 0) {
            speed.x -= 1.5f;
        }
        if (speed.x < 0) {
            speed.x = 0;
        }
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 3)) {
                speed.x = 20;
            }
            if (EnteredFrame(*this, 4)) {
                PlayCommonSound(28);
            }
        }
        return;

    // Story actions
    case 710:
        CheckLedge();
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            StorySealTiming(*this, false);
        }
        if (sequence == 1 && sequence_time >= action_data[0]) {
            NextSequence();
            TurnKeepingSpeed();
            return;
        }
        if (sequence == 2 && EnteredFrame(*this, 2)) {
            GroundStorySeals(*this);
        }
        if (sequence == 3 && sequence_time >= action_data[1]) {
            NextSequence();
        }
        return;
    case 711:
        if (!sequence || sequence == 6) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                SetSequence(6);
                PlayCommonSound(30);
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            speed.x = story_jump_speed.x;
            speed.y = story_jump_speed.y;
            gravity.y = story_jump_gravity;
        }
        if (EnteredSequence(*this, 3)) {
            gravity.y = 0;
            speed.x *= 0.1f;
            speed.y *= 0.1f;
            StorySealTiming(*this, true);
        }
        if (sequence == 3 && sequence_time >= action_data[0]) {
            NextSequence();
            speed.x *= 0.25f;
            speed.y *= 0.25f;
            gravity.y = 0;
            return;
        }
        if (EnteredSequence(*this, 5)) {
            JumpStorySeals(*this);
        }
        return;
    case 720:
        if (sequence == 5) {
            CheckLedge();
        }
        if (sequence == 1) {
            FloatTowardCenter(*this);
            FloatingSparks(*this);
            if (sequence_time >= action_data[0]) {
                NextSequence();
                PlayCharacterSound(8);
                return;
            }
        }
        if (sequence == 2) {
            speed.x *= 0.98f;
            speed.y *= 0.98f;
            if (sequence_time >= 120) {
                gravity.y = 0.25f;
                NextSequence();
                return;
            }
        }
        if (sequence == 3 || sequence == 4) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                SetSequence(5);
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            StartFloatingSeals(*this);
        }
        return;

    case 730:
        if (sequence == 1 || sequence == 2) {
            action_values[1] += 2;
            if (action_values[1] >= 60) {
                action_values[1] = 60;
            }
            SetVelocity(action_values[0], action_values[1]);
        }
        if (sequence == 2) {
            clamp_horizontal = false;
            if (sequence_time % 2 == 0) {
                float parameters[] = {0, 0, 0};
                Spawn(921, position.x, position.y, direction, 1, parameters, 3);
            }
            WrapStoryFlight(*this);
            if (sequence_time >= action_data[0]) {
                if ((direction == 1 && (position.x < 0 || position.x > 640)) ||
                    (direction == -1 && (position.x > 1280 || position.x < 640))) {
                    NextSequence();
                    return;
                }
            }
        }
        if (sequence == 3 || sequence == 4) {
            action_values[1] *= 0.9f;
            SetVelocity(action_values[0], action_values[1]);
            WrapStoryFlight(*this);
        }
        if (sequence == 4 && sequence_time >= action_data[1]) {
            NextSequence();
            return;
        }
        if (Advance()) {
            StartStoryFlight(*this, true);
            SetSequence(1);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            StartStoryFlight(*this, false);
        }
        if (sequence == 4) {
            StoryFlightVolley(*this);
        }
        if (sequence == 5 && EnteredFrame(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;
    case 740:
        FloatTowardCenter(*this);
        if (sequence == 1) {
            FloatingSparks(*this);
            if (sequence_time >= action_data[0]) {
                SetSequence(3);
                return;
            }
        }
        if (sequence == 2) {
            FloatingSparks(*this);
            if (sequence_time >= action_data[0]) {
                SetSequence(3);
                return;
            }
        }
        if (sequence == 4) {
            if (action_values[0] <= 0) {
                if (sequence_time >= action_data[2]) {
                    NextSequence();
                    return;
                }
            } else if (sequence_time >= action_data[1]) {
                NextSequence();
                return;
            }
        }
        if (Advance()) {
            SetSequence(1);
            if (action_values[0] <= 0) {
                if (counters[story::kTimer] <= 0) {
                    LongBarrier(*this);
                } else {
                    StartBarrierSeries(*this);
                    NextBarrier(*this);
                }
            } else {
                NextBarrier(*this);
            }
            return;
        }
        if (EnteredSequence(*this, 1)) {
            if (counters[story::kTimer] <= 0 && g_Difficulty != 0) {
                LongBarrier(*this);
            } else {
                StartBarrierSeries(*this);
                NextBarrier(*this);
            }
        }
        return;
    case 770:
        story::AdvanceStory(*this);
        if (!sequence && EnteredFrame(*this, 7)) {
            story::BeginArmoredCard(*this, 2);
        }
        return;
    case 780:
        switch (sequence) {
        case 0:
            speed.y -= gravity.y;
            if (IsLanding()) {
                action_data[0] = static_cast<short>(speed.x) * 100;
                action_data[1] = static_cast<short>(speed.y) * 100;
                Stop();
                position.y = GroundHeight();
                SetSequence(1);
                ShakeCamera(2);
                PlayCommonSound(22);
                CreateEffect(58, position.x, position.y, direction, -1);
                return;
            }
            break;
        case 2:
        case 3:
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = 0;
                Stop();
                SetSequence(4);
                return;
            }
            break;
        }
        if (Advance()) {
            SetAction(kStoryIdle);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            speed.x = action_data[0] * 0.005f;
            speed.y = -action_data[1] * 0.005f;
            gravity.y = 2;
        }
        if (EnteredSequence(*this, 10)) {
            SetAction(kStoryIdle);
        }
        return;
    case 788:
        if (sequence == 9) {
            ShakeCamera(2);
            if (sequence_time % 2 == 0) {
                StoryDebris(*this);
            }
        }
        if (Advance()) {
            SetAction(kStoryIdle);
            return;
        }
        if (EnteredSequence(*this, 5)) {
            SetAction(kStoryIdle);
        }
        return;
    case 795:
        if (story::LandedDuringEntrance(*this)) {
            SetSequence(1);
            position.y = GroundHeight();
            Stop();
            return;
        }
        story::AdvanceStory(*this);
        return;
    case 797:
        if (!sequence) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(1);
                PlayCommonSound(30);
                position.x = 480;
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        AdvanceOrIdle(*this);
        return;
    case 798:
        if (!sequence) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(1);
                PlayCommonSound(30);
                position.x = 800;
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        story::AdvanceStory(*this);
        return;

    default:
        UpdateCommonAction();
        return;
    }
    Advance();
}

#pragma inline_depth()
