#include "fighters/sanae.h"

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/flight_update.h"
#include "fighters/sanae_shots.h"
#include "fighters/sanae_skills.h"
#include "fighters/sanae_spells.h"
#include "fighters/sanae_story.h"
#include "fighters/spell_update.h"
#include "fighters/story_defense.h"
#include "fighters/story_motion.h"

namespace {

using namespace action_update;

__forceinline void StoryDefense(Sanae& fighter) {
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
            story::ApplyArmor(fighter, 0.25f, 1, 4, 7.5f);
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

// The horizontal wind acts even on the ground. When both fighters reach the
// same wall, keep Sanae one unit inside the edge.
__forceinline void ApplyWind(Sanae& fighter) {
    if (fighter.position.y > fighter.GroundHeight() || fighter.airborne) {
        if (fighter.wind_speed * Sin(fighter.wind_angle) < 0 ||
            fighter.wind_speed * Sin(fighter.wind_angle) > 0) {
            if (fighter.wind_speed * Sin(fighter.wind_angle) > 0) {
                if (fighter.position.y <= 680) {
                    fighter.position.y += fighter.wind_speed * Sin(fighter.wind_angle);
                    if (fighter.position.y > 680) {
                        fighter.position.y = 680;
                    }
                }
            } else {
                fighter.position.y += fighter.wind_speed * Sin(fighter.wind_angle);
            }
            if (fighter.position.y < fighter.GroundHeight() && !fighter.airborne) {
                fighter.position.y = fighter.GroundHeight();
            }
        }
    }
    if (fighter.opponent->WallDirection() == 1) {
        fighter.position.x += Cos(fighter.wind_angle) * fighter.wind_speed * fighter.wind_direction;
        if (fighter.WallDirection() == 1) {
            fighter.position.x = 41;
        }
    } else if (fighter.opponent->WallDirection() == -1) {
        fighter.position.x += Cos(fighter.wind_angle) * fighter.wind_speed * fighter.wind_direction;
        if (fighter.WallDirection() == -1) {
            fighter.position.x = 1239;
        }
    } else {
        fighter.position.x += Cos(fighter.wind_angle) * fighter.wind_speed * fighter.wind_direction;
    }
}

__forceinline void GuardLayer(Sanae& fighter, float height, float (&parameters)[3]) {
    fighter.Spawn(998, fighter.position.x + 57 * fighter.direction, fighter.position.y + height,
                  fighter.direction, 1, parameters, 3);
    parameters[2] = 1;
    fighter.Spawn(998, fighter.position.x + 57 * fighter.direction, fighter.position.y + height,
                  fighter.direction, 1, parameters, 3);
}

__forceinline void ShowGuard(Sanae& fighter) {
    if (fighter.action > Character::kLastHit && fighter.action < 159 &&
        !fighter.guard_effect_active) {
        fighter.guard_effect_active = 1;
        float parameters[] = {0, 0, 0};
        if (fighter.action > Character::kLastHit && fighter.action < 154) {
            GuardLayer(fighter, 94, parameters);
        }
        if (fighter.action > 153 && fighter.action < 158) {
            GuardLayer(fighter, 60, parameters);
        }
        if (fighter.action == Character::kAirGuardAction) {
            GuardLayer(fighter, 100, parameters);
        }
    }
}

__forceinline void StartCharge(Sanae& fighter) {
    fighter.NextSequence();
    fighter.CreateEffect(62,
                         fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                         fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1);
}

// The ring alternates between front and back layers as the angle crosses
// the horizontal axis. A standing charge puts its center in front of Sanae.
__forceinline void ChargedRing(Sanae& fighter, int offset) {
    for (float i = 0; i < 10; ++i) {
        float parameters[] = {i * 36 + RandomRange(25), RandomRange(30) * 0.1f + 15, 2};
        const char layer = 1 - 2 * (Sin(-parameters[0]) >= 0);
        if (offset) {
            fighter.Spawn(848, fighter.position.x + fighter.direction * offset, fighter.position.y,
                          fighter.direction, layer, parameters, 3);
        } else {
            fighter.Spawn(848, fighter.position.x, fighter.position.y, fighter.direction,
                          layer, parameters, 3);
        }
    }
}

__forceinline void LowCharge(Sanae& fighter) {
    if (InterruptGroundAttack(fighter, true)) {
        return;
    }
    if (fighter.speed.x > 0) {
        BrakeSlide(fighter, 0.6f);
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
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 3) && fighter.charging == 1) {
            StartCharge(fighter);
            return;
        }
        if (EnteredFrame(fighter, 4)) {
            fighter.PlayCommonSound(29);
            fighter.speed.x = 12;
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 2)) {
        fighter.PlayCommonSound(29);
        fighter.speed.x = 17.5f;
        ChargedRing(fighter, 0);
    }
}

__forceinline bool LandAirAttack(Sanae& fighter) {
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding()) {
        Land(fighter);
        return true;
    }
    AdvanceOrFall(fighter);
    return false;
}

__forceinline void Rebound(Sanae& fighter) {
    if (LandAirAttack(fighter)) {
        return;
    }
    if (fighter.sequence == 0 && EnteredFrame(fighter, 1)) {
        fighter.PlayCommonSound(27);
    }
    if (fighter.sequence == 1) {
        if (fighter.collision) {
            fighter.action_values[0] = fighter.speed.x;
            fighter.Stop();
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time >= 40) {
            fighter.SetSequence(4);
            return;
        }
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        if (fighter.direction * fighter.input.horizontal < 0) {
            fighter.SetSequence(3);
            fighter.speed.x = -fighter.action_values[0];
            if (fighter.speed.x > -6) {
                fighter.speed.x = -6;
            }
            fighter.speed.y = 10;
            fighter.gravity.y = 0.5f;
            return;
        }
        fighter.speed.x = fighter.action_values[0];
        if (fighter.speed.x < 6) {
            fighter.speed.x = 6;
        }
        fighter.speed.y = 10;
        fighter.gravity.y = 0.5f;
    }
    if (EnteredSequence(fighter, 3) || EnteredSequence(fighter, 4)) {
        fighter.TurnKeepingSpeed();
        fighter.SetAction(Character::kFalling);
    }
}

__forceinline void Backstep(Sanae& fighter, bool escape) {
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
        fighter.SetHorizontalSpeed(-10);
        fighter.speed.y = 4;
        fighter.gravity.y = 0.4f;
        BackDashBurst(fighter, 80);
        fighter.wind_angle = 180;
        fighter.Spawn(950, 320, 240, fighter.direction, 1, 0, 0);
    }
}

__forceinline void AirDash(Sanae& fighter, bool back, bool escape) {
    if (!back) {
        fighter.action_data[0] = 0;
    }
    fighter.SetHorizontalSpeed(back ? (escape ? -11 : -10) : (escape ? 11 : 10));
    fighter.speed.y = escape ? 4.0f : 4.5f;
    fighter.gravity.y = 0.5f;
    if (back) {
        BackDashBurst(fighter, 120);
    } else {
        DashBurst(fighter, 80, 110);
    }
}

} // namespace

void Sanae::Update() {
    using namespace action_update;
    using namespace sanae_update;

    center_x = 0;
    center_y = 86;
    if (control_mode == kStoryOpponent) {
        StoryDefense(*this);
    }
    if (action == 610 && accumulated_damage <= 2500) {
        stagger_scale = 0;
    }
    if (!hit_stop && (!time_stop || grayscale_time) && !opponent->time_stop && wind_speed != 0) {
        ApplyWind(*this);
    }
    if (!time_stop) {
        wind_speed -= 0.2f;
        if (wind_speed < 0) {
            wind_speed = 0;
        }
    }
    if (!time_stop) {
        if (assist_cooldowns[0] > 0) {
            --assist_cooldowns[0];
        }
        if (assist_cooldowns[1] > 0) {
            --assist_cooldowns[1];
        }
    }
    ShowGuard(*this);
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
        Jump(*this, 0, 14, 0.5f);
        return;
    case kJumpForward:
        Jump(*this, 5, 14, 0.5f);
        return;
    case kJumpBack:
        Jump(*this, -5, 14, 0.5f);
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
        if (IsLanding() && sequence == 1) {
            position.y = GroundHeight();
            Stop();
            SetSequence(2);
            return;
        }
        if (FinishWakeup(*this)) {
            return;
        }
        if (sequence == 2 && frame == 2 && !frame_time) {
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
        if (IsLanding() && sequence == 1) {
            position.y = GroundHeight();
            Stop();
            SetSequence(2);
            return;
        }
        if (FinishWakeup(*this)) {
            return;
        }
        if (sequence == 2 && frame == 2 && !frame_time) {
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
        if (FinishWakeup(*this, kCrouching)) {
            return;
        }
        if (!sequence && frame == 4 && !frame_time) {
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
            SetHorizontalSpeed(10);
            DashBurst(*this, 80, 80);
        }
        return;
    case kDashBack:
        Backstep(*this, false);
        return;
    case kAirDashForward:
        if (EndAirDash(*this)) {
            return;
        }
        if (sequence == 1 || sequence == 2) {
            DashDust(*this, false);
        }
        Advance();
        if (sequence == 0 && EnteredFrame(*this, 2)) {
            AirDash(*this, false, false);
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
        if (sequence == 0 && EnteredFrame(*this, 2)) {
            AirDash(*this, true, false);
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
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 10, 18, 0.85f);
        return;
    case kJumpCancelBack:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, -10, 18, 0.85f);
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
        if (EnteredSequence(*this, 1)) {
            PlayCommonSound(31);
        }
        if (sequence == 2 || sequence == 0) {
            speed.y -= gravity.y;
        }
        if (sequence == 1) {
            if (!frame_time && !frame && !sequence_time) {
                Spawn(950, 320, 240, direction, 1, 0, 0);
            }
            ++action_data[3];
            action_values[0] += 0.75f;
            if (action_values[0] > 12.5f) {
                action_values[0] = 12.5f;
            }
            if (weather == kFreeGuardEscape) {
                SpendSpirit(5, 1);
            } else {
                SpendSpirit(10, 1);
            }
            wind_direction = direction;
            wind_speed = action_values[0] * (1 + (weather == kFreeGuardEscape) * 0.3f);
            wind_angle = action_values[1];
            speed.x = 0;
            speed.y = 0;
            if (flight_update::CanRecover(*this, 10)) {
                TurnKeepingSpeed();
                NextSequence();
                return;
            }
        }
        if (IsLanding()) {
            position.y = GroundHeight();
            gravity.y = 0;
            speed.y = 0;
            if (sequence <= 1) {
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
            action_values[0] += 0.3f;
            if (action_values[0] > 12) {
                action_values[0] = 12;
            }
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
        } else {
            HighJump(*this, 0, 22.5f, 0.85f);
        }
        return;
    case 221:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 10, 18, 0.85f);
        return;
    case kEscapeDownBack:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, -10, 18, 0.85f);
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
            AirDash(*this, true, true);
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
            AirDash(*this, false, true);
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
        if (frame > 0) {
            BrakeForward(*this, 1.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 1)) {
            speed.x = 10;
            preserve_speed = false;
        }
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(28);
        }
        return;
    case 302:
        CheckLedge();
        if (!input.buttons[0]) {
            charging = 0;
        }
        if (speed.x > 0) {
            BrakeForward(*this, 1.25f);
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
        }
        if (!sequence && EnteredFrame(*this, 4)) {
            if (charging) {
                StartCharge(*this);
                return;
            }
            PlayCommonSound(29);
            speed.x = 10;
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 5)) {
                PlayCommonSound(29);
                speed.x = 15;
            }
            if (EnteredFrame(*this, 6)) {
                ChargedRing(*this, 90);
            }
        }
        return;
    case 303:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (preserve_speed > 0) {
            BrakeSlide(*this, 0.6f);
        } else if (frame >= 3) {
            BrakeForward(*this, 0.75f);
        }
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(28);
            speed.x = 7.5f;
        }
        return;
    case 304:
        LowCharge(*this);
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

    // Air attacks
    case 306:
        if (LandAirAttack(*this)) {
            return;
        }
        if (!sequence && frame == 3 && !frame_time) {
            PlayCommonSound(28);
        }
        return;
    case 307:
        if (!input.buttons[0]) {
            charging = 0;
        }
        if (LandAirAttack(*this)) {
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence && EnteredFrame(*this, 4)) {
            PlayCommonSound(29);
            speed.x = -4;
            speed.y = 7;
            gravity.y = 0.5f;
        }
        return;
    case 308:
        Rebound(*this);
        return;
    case 309:
        if (LandAirAttack(*this)) {
            return;
        }
        if (EnteredFrame(*this, 4)) {
            speed.x = 2;
            speed.y = 15;
            gravity.y = 0.85f;
        }
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(29);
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

    // Dash attacks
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
        if (frame > 0) {
            BrakeForward(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            speed.x = 10;
            preserve_speed = false;
        }
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(28);
        }
        return;
    case 322:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame >= 4) {
            BrakeForward(*this, 1.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            speed.x = 25;
            PlayCommonSound(29);
            preserve_speed = false;
        }
        return;

    // Shots
    case 400:
        OrbitVolley<kHorizontal, false>(*this);
        return;
    case 401:
        OrbitVolley<kDiagonal, false>(*this);
        return;
    case 402:
        OrbitVolley<kLow, false>(*this);
        return;
    case 404:
        OrbitVolley<kHorizontal, true>(*this);
        return;
    case 406:
        OrbitVolley<kDiagonal, true>(*this);
        return;
    case 408:
        CheckLedge();
        if (frame >= 5) {
            BrakeForward(*this, 0.35f);
        }
        AdvanceOrIdle(*this);
        if (sequence == 0 && EnteredFrame(*this, 4)) {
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
        if (!input.buttons[2]) {
            charging = 0;
        }
        if (Advance()) {
            SetAction(kIdle);
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
        }
        if (!sequence) {
            if (!frame_time && frame == 4 && charging) {
                CreateEffect(62, position.x - direction * 40, position.y + 212, direction, 1);
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 5)) {
                StraightShot(*this, 0);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 5)) {
            StraightShot(*this, 5);
        }
        return;
    case 411:
        CheckLedge();
        if (!input.buttons[2]) {
            charging = 0;
        }
        if (Advance()) {
            SetAction(kIdle);
        }
        if (!sequence && EnteredFrame(*this, 1)) {
            LowShot(*this);
        }
        return;
    case 412:
        AssistShot(*this, false);
        return;
    case 413:
        if (sequence == 0 || sequence == 3) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding() && sequence < 3) {
                SetSequence(3);
                Stop();
                position.y = GroundHeight();
                return;
            }
        }
        if (Advance()) {
            SetAction(kIdle);
        }
        if (EnteredSequence(*this, 1)) {
            float parameters[] = {-65, 20, 0};
            Spawn(808, position.x + direction * 60, position.y - 150, direction, 1, parameters, 3);
            speed.x = 4;
            speed.y = 9.5f;
            gravity.y = 0.35f;
            SpendShot(*this);
        }
        return;
    case 414:
        if (sequence == 2) {
            CheckLedge();
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            SetSequence(2);
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        if (!input.buttons[2]) {
            charging = 0;
        }
        if (Advance()) {
            SetAction(kIdle);
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kFalling);
        }
        if (!sequence) {
            if (!frame_time && frame == 4 && charging) {
                CreateEffect(62, position.x - direction * 32, position.y + 223, direction, 1);
                NextSequence();
                return;
            }
            if (!frame_time && frame == 5) {
                StraightShot(*this, 0);
            }
            if (!frame_time && frame == 13) {
                gravity.y = 0.5f;
            }
        }
        if (sequence == 1) {
            if (!frame_time && frame == 5) {
                StraightShot(*this, 5);
            }
            if (!frame_time && frame == 13) {
                gravity.y = 0.5f;
            }
        }
        return;
    case 415:
        if (sequence == 3) {
            CheckLedge();
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 3) {
            SetSequence(3);
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
        }
        if (!input.buttons[2]) {
            charging = 0;
        }
        if (Advance()) {
            SetAction(kIdle);
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
        }
        if (!sequence && EnteredFrame(*this, 1)) {
            LowShot(*this);
        }
        if (sequence == 2 && EnteredFrame(*this, 4)) {
            gravity.y = 0.5f;
        }
        return;
    case 416:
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
        AssistShot(*this, true);
        return;
    case 417:
        if (LandAirAttack(*this)) {
            return;
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
        }
        if (sequence == 2 && EnteredFrame(*this, 2)) {
            PlayCommonSound(29);
            float parameters[] = {-65, 20, 0};
            Spawn(808, position.x + direction * 60, GroundHeight() - 150,
                  direction, 1, parameters, 3);
            speed.x = -3;
            speed.y = 5;
            gravity.y = 0.5f;
            SpendShot(*this);
        }
        return;
    case 418:
        CheckLedge();
        if (frame >= 9) {
            speed.x -= 0.5f;
        }
        if (speed.x < 0) {
            speed.x = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            PlayCommonSound(29);
            preserve_speed = false;
        }
        if (EnteredFrame(*this, 9)) {
            PlayCommonSound(29);
            collision = kNoContact;
        }
        return;

    // Skills
    case 500:
        Star(*this, 0);
        return;
    case 501:
        Star(*this, -45);
        return;
    case 505:
        TwinWaves(*this, false);
        return;
    case 506:
        TwinWaves(*this, true);
        return;
    case 510:
        Rain<false, false>(*this);
        return;
    case 511:
        Rain<false, true>(*this);
        return;
    case 512:
        if (!BeginRain<true, false>(*this)) {
            return;
        }
        if (sequence == 1) {
            EmitRain<true, false>(*this);
            if (sequence_time >= 60 || (sequence_time >= 10 && !charging)) {
                PlayCharacterSound(23);
                NextSequence();
                return;
            }
        }
        if (sequence == 2 && EnteredFrame(*this, 7)) {
            gravity.y = 0.5f;
        }
        return;
    case 513:
        Rain<true, true>(*this);
        return;
    case 520:
        WindBall(*this, 5, 4);
        return;
    case 521:
        WindBall(*this, 4, 8);
        return;
    case 525:
        Fan(*this, false);
        return;
    case 526:
        Fan(*this, false);
        return;
    case 527:
    case 528:
        if (sequence == 1) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                NextSequence();
                return;
            }
        }
        Fan(*this, true);
        return;
    case 530:
        WindField(*this, 0);
        return;
    case 531:
        WindField(*this, 1);
        return;
    case 540:
        Rush<false, false>(*this);
        return;
    case 541:
        Rush<false, true>(*this);
        return;
    case 542:
        Rush<true, false>(*this);
        return;
    case 543:
        Rush<true, true>(*this);
        return;
    case 545:
        Eruption<false, false>(*this);
        return;
    case 546:
        Eruption<false, true>(*this);
        return;
    case 547:
        Eruption<true, false>(*this);
        return;
    case 548:
        Eruption<true, true>(*this);
        return;
    case 550:
        GuardAssist(*this, false, 9);
        return;
    case 551:
        GuardAssist(*this, false, 12);
        return;
    case 552:
        GuardAssist(*this, true, 9);
        return;
    case 553:
        GuardAssist(*this, true, 12);
        return;
    case 560:
        Pillar<false, false>(*this);
        return;
    case 561:
        Pillar<false, true>(*this);
        return;
    case 562:
        Pillar<true, false>(*this);
        return;
    case 563:
        Pillar<true, true>(*this);
        return;
    case 565:
        SkipRecovery(*this, 10);
        return;
    case 566:
        SkipRecovery(*this, 20);
        return;
    case 570:
        TimedAssist(*this, false);
        return;
    case 571:
        TimedAssist(*this, true);
        return;

    // Spells
    case 600:
        ExpandingOrbit(*this);
        return;
    case 601:
        FivePoints(*this, false);
        return;
    case 651:
        FivePoints(*this, true);
        return;
    case 602:
        GrowingStar(*this);
        return;
    case 603:
        CheckLedge();
        SetSpellBackground(0, 2);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            CastAtAnchor(*this, true);
        }
        if (!frame_time && (frame == 5 || frame == 9 || frame == 13 || frame == 17)) {
            PlayCharacterSound(30);
            float parameters[] = {RandomRange(60) * 0.1f + 2, 17.5f, 0};
            Spawn(853, position.x + 15 * direction, position.y + 215, direction, 1, parameters, 3);
            collision = kHitContact;
        }
        return;
    case 604:
        CheckLedge();
        SetSpellBackground(0, 2);
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 4)) {
            CastAtAnchor(*this, true);
        }
        if (EnteredSequence(*this, 2)) {
            float parameters[] = {0, 0, 2};
            Spawn(854, position.x + direction * 100, GroundHeight(), direction, 1, parameters, 3);
            Spawn(854, position.x - direction * 100, GroundHeight(), -direction, 1, parameters, 3);
        }
        return;
    case 605:
        Dive(*this);
        return;
    case 606:
        CheckLedge();
        SetSpellBackground(0, 2);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            CastAtAnchor(*this, true);
        }
        if (EnteredSequence(*this, 2)) {
            float parameters[] = {0, 0, 0};
            Spawn(856, opponent->position.x, opponent->position.y + 350,
                  direction, 1, parameters, 3);
            PlayCharacterSound(109);
        }
        if (sequence == 2 && sequence_time >= 30) {
            NextSequence();
            return;
        }
        if (sequence == 4 && sequence_time >= 16) {
            NextSequence();
            return;
        }
        return;
    case 607:
        CheckLedge();
        SetSpellBackground(0, 2);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            CastAtAnchor(*this, true);
        }
        if (EnteredSequence(*this, 2)) {
            PlayCharacterSound(111);
            float parameters[] = {-90, 45, 0};
            AnchorOrbit(*this, 857, parameters);
        }
        if (sequence == 2 && sequence_time >= 180) {
            NextSequence();
            return;
        }
        return;
    case 608:
        ScatteredRays(*this, false);
        return;
    case 658:
        ScatteredRays(*this, true);
        return;
    case 610:
        Crossfire(*this);
        return;
    case 611:
        RecoilShot(*this);
        return;
    case 612:
        CheckLedge();
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 5)) {
                float parameters[] = {0, 0, 0, 0};
                Spawn(863, position.x + direction * 70, position.y + 165,
                      direction, 1, parameters, 4);
                PlayCharacterSound(7);
            }
            if (!sequence && frame == 3 && !frame_time) {
                pending_time_stop = 40;
                PlayCommonSound(23);
                CreateEffect(115, position.x - direction * 22, position.y + 104, direction, 1);
                UseCard(0, 0, 60);
                ReduceCardWeather();
            }
        }
        return;
    case 613:
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                SetSequence(2);
                position.y = GroundHeight();
                return;
            }
        }
        if (sequence == 1 && sequence_time > 20) {
            SetAction(kFalling);
            return;
        }
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 3)) {
                speed.x = 0;
                speed.y = 0;
                gravity.y = 0;
                CastSpell(*this, -46, 150);
            }
            if (EnteredFrame(*this, 6)) {
                PlayCharacterSound(7);
                speed.x = -4;
                speed.y = 8;
                gravity.y = 0.5f;
                float parameters[] = {0, 0, 1, 0};
                Spawn(863, position.x + direction * 30, position.y + 62,
                      direction, 1, parameters, 4);
            }
        }
        return;
    case 695:
        SystemCard(*this, 5);
        return;
    case 696:
        CheckLedge();
        if (frame > 5) {
            BrakeForward(*this, 3);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            speed.x = 15;
        }
        if (EnteredFrame(*this, 4)) {
            PlayCommonSound(29);
            preserve_speed = false;
        }
        return;

    // Story movement, card transitions and entrances
    case 707:
        story::Dash(*this);
        return;
    case 708:
        story::Backstep(*this, false);
        return;
    case 710:
        StorySpread(*this, false);
        return;
    case 711:
        StorySpread(*this, true);
        return;
    case 720:
        StoryVolley(*this);
        return;
    case 721:
        AirStoryVolley(*this);
        return;
    case 770:
        if (Advance()) {
            SetAction(kIdle);
        }
        if (!sequence && EnteredFrame(*this, 5)) {
            story::BeginArmoredCard(*this, 0);
        }
        return;
    case 780:
        switch (sequence) {
        case 1:
        case 2:
        case 3:
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(4);
                return;
            }
            break;
        case 5:
            speed.x = 5;
            break;
        case 7:
        case 8:
        case 9:
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.x = 480;
                position.y = GroundHeight();
                SetSequence(10);
                return;
            }
            break;
        }
        if (Advance()) {
            SetAction(kStoryIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            speed.y = 20;
            gravity.y = 0.75f;
            CreateEffect(63, position.x, position.y, direction, 1);
        }
        if (EnteredSequence(*this, 5)) {
            SetAction(kStoryIdle);
            return;
        }
        if (EnteredSequence(*this, 7)) {
            const float distance = position.x - 480;
            speed.x = distance / 40;
            speed.y = 15;
            gravity.y = 0.75f;
        }
        if (EnteredSequence(*this, 11)) {
            SetAction(kStoryIdle);
        }
        return;
    case 788:
        if (Advance()) {
            SetAction(kStoryIdle);
            return;
        }
        if (EnteredSequence(*this, 4)) {
            SetAction(kStoryIdle);
            return;
        }
        if (EnteredSequence(*this, 26)) {
            SetSequence(24);
        }
        return;
    case 791:
        speed.y -= gravity.y;
        if (speed.y < 0) {
            speed.y = 0;
        }
        if (Advance()) {
            SetAction(kStoryIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            CreateEffect(63, position.x, position.y, direction, 1);
            clamp_horizontal = false;
            speed.x = 20;
            speed.y = 20;
            gravity.y = 0.2f;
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
