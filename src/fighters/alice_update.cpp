#include "fighters/alice.h"

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/alice_shots.h"
#include "fighters/alice_skills.h"
#include "fighters/alice_spells.h"
#include "fighters/alice_story.h"
#include "fighters/flight_update.h"
#include "fighters/spell_update.h"
#include "fighters/story_defense.h"
#include "input/progress.h"
#include "sound/track.h"

#include <cstring>

namespace {

using namespace action_update;

__forceinline void StoryDefense(Alice& fighter) {
    if (fighter.cards >= 1) {
        switch (fighter.hand[0].id) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
            story::ApplyArmor(fighter, 0.25f, 2, 3, 6);
            break;
        case 12:
        case 13:
        case 14:
        case 15:
            story::ApplyArmor(fighter, 0.5f, 2, 3, 6);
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

__forceinline void Backstep(Alice& fighter, short last_ground_frame) {
    if (fighter.sequence == 0 && fighter.frame <= last_ground_frame) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 3) {
        fighter.CheckLedge();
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
    if (fighter.sequence == 0 && EnteredFrame(fighter, 2)) {
        fighter.SetHorizontalSpeed(-10);
        fighter.speed.y = 4.5f;
        fighter.gravity.y = 0.6f;
        BackDashBurst(fighter, 80);
    }
}

__forceinline void AirDash(Alice& fighter, bool back) {
    if (!back) {
        fighter.action_data[0] = 0;
    }
    fighter.SetHorizontalSpeed(back ? -8.5f : 8.5f);
    fighter.speed.y = 5;
    fighter.gravity.y = 0.6f;
    if (back) {
        BackDashBurst(fighter, 120);
    } else {
        DashBurst(fighter, 80, 110);
    }
}

__forceinline void AccelerateFlight(Alice& fighter) {
    fighter.action_values[0] += 0.3f;
    if (fighter.action_values[0] > 12) {
        fighter.action_values[0] = 12;
    }
}

// Each melee doll receives a direction, speed and animation index. Most
// variants use a stationary doll and only change the animation.
__forceinline void StrikeDoll(Alice& fighter, int x, int y, float animation) {
    float parameters[] = {0, 0, animation};
    fighter.Spawn(849, fighter.position.x + x * fighter.direction,
                  fighter.position.y + y, fighter.direction, 1, parameters, 3);
}

__forceinline void LowVolley(Alice& fighter) {
    if (InterruptGroundAttack(fighter, true)) {
        return;
    }
    if (fighter.speed.x > 0) {
        BrakeForward(fighter, 1);
    }
    if (fighter.frame >= 4 && fighter.frame <= 6) {
        if (fighter.action_data[0] % 4 == 0 && fighter.action_data[1] <= 4) {
            float parameters[] = {-10.0f - fighter.action_data[1] * 13.0f, 20, 11};
            fighter.Spawn(849, fighter.position.x + 30, fighter.position.y + 100,
                          fighter.direction, 1, parameters, 3);
            ++fighter.action_data[1];
        }
        ++fighter.action_data[0];
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kCrouching);
    }
}

// The two six-doll rings start at different offsets and use different
// animations. Each invocation contributes six to the doll counter.
__forceinline void StrikeRing(Alice& fighter, int x, int y, float animation) {
    for (int i = 0; i < 6; ++i) {
        float parameters[] = {-static_cast<float>(i) * 60, 13, animation};
        fighter.Spawn(849, fighter.position.x + x * fighter.direction,
                      fighter.position.y + y, fighter.direction, 1, parameters, 3);
        ++fighter.action_data[1];
    }
}

__forceinline void ChargedDash(Alice& fighter) {
    if (InterruptGroundAttack(fighter, true)) {
        return;
    }
    BrakeForward(fighter, 1.5f);
    if (!fighter.input.buttons[0]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 7)) {
            if (fighter.charging == 1) {
                fighter.NextSequence();
                fighter.CreateEffect(62, fighter.position.x - 33 * fighter.direction,
                                     fighter.position.y + 112, fighter.direction, -1);
                return;
            }
            fighter.speed.x = 15;
        }
        if (EnteredFrame(fighter, 9)) {
            fighter.PlayCommonSound(29);
            fighter.preserve_speed = false;
        }
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 11)) {
            fighter.speed.x = 19;
        }
        if (EnteredFrame(fighter, 12)) {
            fighter.PlayCommonSound(29);
        }
    }
}
} // namespace

void Alice::Update() {
    using namespace action_update;
    using namespace alice_update;

    center_x = 0;
    center_y = 100;
    if (control_mode == kStoryOpponent) {
        StoryDefense(*this);
    }
    if (IsHit()) {
        release_doll = false;
    }
    if (++orbit_angle >= 360) {
        orbit_angle = 0;
    }
    if (hp <= 0) {
        std::memset(doll_counts, 0, 2 * sizeof(short));
    }
    GuardEffect(*this, 60, 110, 60, 100);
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
        SetHorizontalSpeed(-6);
        break;
    case kJump:
        Jump(*this, 0, 15, 0.65f);
        return;
    case kJumpForward:
        Jump(*this, 5, 15, 0.65f);
        return;
    case kJumpBack:
        Jump(*this, -5, 15, 0.65f);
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
        CheckLedge();
        if (FinishWakeup(*this)) {
            return;
        }
        if (EnteredFrame(*this, 8)) {
            Stop();
        }
        if (EnteredFrame(*this, 13)) {
            FaceAfterWakeup(*this);
        }
        return;
    case 198:
        CheckLedge();
        if (FinishWakeup(*this)) {
            return;
        }
        if (EnteredFrame(*this, 8)) {
            Stop();
        }
        if (EnteredFrame(*this, 13)) {
            FaceAfterWakeup(*this);
        }
        return;
    case kLastWakeup:
        CheckLedge();
        if (FinishWakeup(*this)) {
            return;
        }
        if (EnteredFrame(*this, 5)) {
            FaceAfterWakeup(*this);
        }
        return;

    // Dashes and jump cancels
    case kDashForward:
        CheckLedge();
        preserve_speed = true;
        if (speed.x > 9) {
            speed.x -= 0.5f;
            if (speed.x < 9) {
                speed.x = 9;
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
        if (sequence == 0 && frame == 2 && !frame_time) {
            SetHorizontalSpeed(10);
            DashBurst(*this, 80, 80);
        }
        return;
    case kDashBack:
        Backstep(*this, 1);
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
            AirDash(*this, false);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;
    case kAirDashBack:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            frame_time = 0;
            SetAction(kLand);
            return;
        }
        if (sequence < 3) {
            DashDust(*this, true);
        }
        Advance();
        if (sequence == 0 && EnteredFrame(*this, 1)) {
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
        HighJump(*this, 0, 19, 0.65f, false);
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
        HighJump(*this, 9, 15, 0.65f, false);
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
        HighJump(*this, -9, 15, 0.65f, false);
        return;
    case 211:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 2, 19, 0.65f, false);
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
        HighJump(*this, 0, 19, 0.65f, false);
        return;
    case kEscapeForward:
        CheckLedge();
        preserve_speed = true;
        Advance();
        if (sequence == 1) {
            DashDust(*this, false);
            ++action_data[0];
            if ((direction * input.horizontal <= 0 && action_data[0] >= 13) ||
                action_data[0] > 45) {
                SetAction(kDashStop);
                return;
            }
        }
        if (sequence == 0 && frame == 4 && !frame_time) {
            SetHorizontalSpeed(5);
            DashBurst(*this, 80, 80);
        }
        return;
    case kEscapeBack:
        Backstep(*this, 0);
        return;
    case kEscapeAirBack:
        if (EndAirDash(*this)) {
            return;
        }
        if (sequence == 1 || sequence == 2) {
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
        if (sequence == 1 || sequence == 2) {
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
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 2)) {
            StrikeDoll(*this, 30, 100, 1);
        }
        return;
    case 302:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (preserve_speed) {
            BrakeSlide(*this, 0.5f);
        }
        if (!input.buttons[0]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 3)) {
            if (charging) {
                CreateEffect(62, position.x - 20 * direction,
                                     position.y + 120, direction, 1);
                NextSequence();
                return;
            }
            PlayCommonSound(29);
            StrikeDoll(*this, 110, 105, 8);
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 1 && EnteredFrame(*this, 1)) {
            PlayCommonSound(29);
            StrikeDoll(*this, 110, 105, 26);
        }
        return;
    case 303:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (preserve_speed > 0 || speed.x > 0) {
            BrakeSlide(*this, 0.6f);
        }
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (EnteredFrame(*this, 2)) {
            speed.x = 6;
        }
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(28);
        }
        return;
    case 304:
        LowVolley(*this);
        return;
    case 305:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame > 3) {
            BrakeForward(*this, 0.75f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 2)) {
            PlayCommonSound(29);
        }
        return;

    // Air attacks
    case 306:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredFrame(*this, 4)) {
            PlayCommonSound(27);
        }
        return;
    case 307:
        if (sequence == 1) {
            CheckLedge();
        } else {
            if (frame >= 11) {
                speed.y -= gravity.y;
            }
            if (IsLanding() && frame >= 0) {
                SetSequence(1);
                Stop();
                position.y = GroundHeight();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
        }
        if (!sequence && EnteredFrame(*this, 3)) {
            PlayCommonSound(29);
            StrikeDoll(*this, 50, 140, 16);
        }
        return;
    case 308:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                StrikeRing(*this, 25, 95, 17);
            }
            if (EnteredFrame(*this, 5)) {
                speed.x = -4;
                speed.y = 8;
            }
            if (EnteredFrame(*this, 7)) {
                PlayCommonSound(29);
            }
        }
        if (!frame_time && sequence == 1) {
            collision = kNoContact;
        }
        return;
    case 309:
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
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 4)) {
            SetAction(kFalling);
        }
        if (!sequence && EnteredFrame(*this, 3)) {
            StrikeRing(*this, 30, 120, 24);
        }
        if (sequence == 1 && EnteredFrame(*this, 1)) {
            PlayCommonSound(29);
        }
        if (sequence == 2 && EnteredFrame(*this, 4)) {
            gravity.y = 0.5f;
        }
        if (!frame_time && sequence == 1) {
            collision = kNoContact;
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
        if (frame > 3) {
            BrakeForward(*this, 1);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(28);
            speed.x = 10;
            preserve_speed = false;
        }
        return;
    case 322:
        ChargedDash(*this);
        return;

    // Light shots
    case 400:
        CheckLedge();
        LightShot(*this, false, false);
        if (EnteredSequence(*this, 4)) {
            SetAction(kIdle);
            return;
        }
        ShotTimer(*this, false, false);
        return;
    case 401:
        CheckLedge();
        LightShot(*this, true, false);
        if (EnteredSequence(*this, 4)) {
            SetAction(kIdle);
            return;
        }
        ShotTimer(*this, true, false);
        return;
    case 402:
        CheckLedge();
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (EnteredFrame(*this, 4)) {
            float parameters[] = {0, 0, 7};
            Spawn(801, position.x + 20 * direction, position.y + 90,
                  direction, 1, parameters, 3);
            PlayCharacterSound(2);
            SpendSpirit(200, 45);
            collision = kHitContact;
            GainCardGauge(30);
        }
        return;
    case 404:
        if (LightShotLanding(*this)) {
            SetSequence(8);
            position.y = GroundHeight();
            Stop();
            return;
        }
        LightShot(*this, false, true);
        if (EnteredSequence(*this, 4)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 8)) {
            SetAction(kFalling);
        }
        ShotTimer(*this, false, true);
        return;
    case 405:
        if (LightShotLanding(*this)) {
            SetSequence(8);
            position.y = GroundHeight();
            Stop();
            return;
        }
        LightShot(*this, true, true);
        if (EnteredSequence(*this, 4)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 8)) {
            SetAction(kFalling);
        }
        ShotTimer(*this, true, true);
        return;
    case 406:
        if (LightShotLanding(*this)) {
            SetSequence(8);
            position.y = GroundHeight();
            Stop();
            return;
        }
        LightShot(*this, false, true);
        if (EnteredSequence(*this, 4)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 8)) {
            SetAction(kFalling);
        }
        ShotTimer(*this, false, true);
        return;
    case 408:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame >= 6) {
            speed.x -= 0.5f;
        }
        if (speed.x < 0) {
            speed.x = 0;
            preserve_speed = false;
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            StrikeDoll(*this, 30, 100, 19);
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
        if (Advance()) {
            SetAction(kFalling);
            return;
        }
        return;

    // Heavy shots
    case 410:
        CheckLedge();
        if (!input.buttons[2]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 3)) {
            ThrowDoll(*this, -45, 40, 5, 108);
            SpendSpirit(200, 60);
            GainCardGauge(30);
            collision = kHitContact;
            return;
        }
        if (EnteredSequence(*this, 1)) {
            if (!charging) {
                SetAction(kIdle);
                return;
            }
            CreateEffect(62, position.x - direction * 66, position.y + 148, direction, 1);
        }
        return;
    case 411:
        CheckLedge();
        if (!input.buttons[2]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 3)) {
            ThrowDoll(*this, 0, 40, 5, 108);
            collision = kHitContact;
            SpendSpirit(200, 60);
            GainCardGauge(30);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            if (!charging) {
                SetAction(kIdle);
                return;
            }
            CreateEffect(62, position.x - direction * 66, position.y + 148, direction, 1);
        }
        return;
    case 419:
        BackwardShot(*this);
        return;
    case 412:
        CheckLedge();
        if (!input.buttons[2]) {
            charging = 0;
        }
        if (!sequence && EnteredFrame(*this, 10)) {
            speed.x = 0;
        }
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 9)) {
                ThrowDoll(*this, -80, 40, 5, 108);
                collision = kHitContact;
                SpendSpirit(200, 60);
                GainCardGauge(30);
                return;
            }
            if (EnteredFrame(*this, 10)) {
                speed.x = 34;
            }
        }
        if (EnteredSequence(*this, 1)) {
            if (!charging) {
                SetAction(kIdle);
                return;
            }
            CreateEffect(62, position.x - direction * 66, position.y + 148, direction, 1);
        }
        return;
    case 414:
        if (HeavyShotLanding(*this)) {
            SetSequence(2);
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                ThrowDoll(*this, 45, 40, 20, 100);
                SpendSpirit(200, 60);
                collision = kHitContact;
                GainCardGauge(30);
                return;
            }
            if (EnteredFrame(*this, 11) && charging == 1) {
                CreateEffect(62, position.x - 47 * direction, position.y + 185, direction, 1);
                NextSequence();
                return;
            }
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        return;
    case 415:
        if (HeavyShotLanding(*this)) {
            SetSequence(2);
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                ThrowDoll(*this, 0, 40, 20, 100);
                collision = kHitContact;
                SpendSpirit(200, 60);
                GainCardGauge(30);
                return;
            }
            if (EnteredFrame(*this, 11) && charging == 1) {
                CreateEffect(62, position.x - 47 * direction, position.y + 185, direction, 1);
                NextSequence();
                return;
            }
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        return;
    case 416:
        if (HeavyShotLanding(*this)) {
            SetSequence(2);
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 5)) {
                ThrowDoll(*this, 80, 40, 20, 100);
                collision = kHitContact;
                SpendSpirit(200, 60);
                GainCardGauge(30);
                return;
            }
            if (EnteredFrame(*this, 8) && charging == 1) {
                CreateEffect(62, position.x - 47 * direction, position.y + 185, direction, 1);
                NextSequence();
                return;
            }
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        return;
    case 418:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        BrakeSlide(*this, 0.35f);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 2)) {
            AlternatingDoll(*this, 21, -1);
        }
        if (EnteredFrame(*this, 3)) {
            AlternatingDoll(*this, 23, 1);
        }
        if (EnteredFrame(*this, 4)) {
            AlternatingDoll(*this, 21, -1);
        }
        if (EnteredFrame(*this, 5)) {
            AlternatingDoll(*this, 23, 1);
        }
        return;

    // Skill cards
    case 500:
        CheckLedge();
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 3)) {
            DollLaunch(*this, 810, 20, 30, 8, 100, 3);
        }
        return;
    case 501:
        GroundLaunch(*this, false, -5);
        return;
    case 505:
        GroundLaunch(*this, true, 0);
        return;
    case 506:
        GroundLaunch(*this, true, -45);
        return;
    case 507:
        AirLaunch(*this, 0);
        return;
    case 508:
        AirLaunch(*this, 45);
        return;
    case 510:
        CheckLedge();
        AdvanceOrIdle(*this);
        OrbitDolls(*this, false, 0);
        return;
    case 511:
        CheckLedge();
        AdvanceOrIdle(*this);
        OrbitDolls(*this, false, 1);
        return;
    case 512:
        if (sequence == 4) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding() && sequence == 3) {
                position.y = GroundHeight();
                Stop();
                SetSequence(4);
                return;
            }
        }
        AdvanceOrIdle(*this);
        OrbitDolls(*this, true, 0);
        return;
    case 513:
        if (sequence == 4) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding() && sequence == 3) {
                FinishOrbit(*this);
                return;
            }
        }
        AdvanceOrIdle(*this);
        OrbitDolls(*this, true, 1);
        return;
    case 520:
        JumpVolley(*this, false, false);
        return;
    case 521:
        JumpVolley(*this, false, true);
        return;
    case 522:
        JumpVolley(*this, true, false);
        return;
    case 523:
        JumpVolley(*this, true, true);
        return;
    case 525:
        ChargedBarrage(*this, false);
        return;
    case 526:
        ChargedBarrage(*this, true);
        return;
    case 530:
        DollCommand(*this, false);
        return;
    case 531:
        DollCommand(*this, true);
        return;
    case 540:
        CheckLedge();
        Formation(*this, false, false);
        return;
    case 541:
        CheckLedge();
        Formation(*this, false, true);
        return;
    case 542:
        if (sequence == 8) {
            CheckLedge();
        }
        Formation(*this, true, false);
        return;
    case 543:
        if (sequence == 8) {
            CheckLedge();
        }
        Formation(*this, true, true);
        return;
    case 545:
        CheckLedge();
        if (sequence == 1 || sequence == 2) {
            PlaceDoll(*this, 4);
        }
        if (sequence == 2 && sequence_time >= 43 - skill_levels[6] * 3) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            PlacementCost(*this);
        }
        if (EnteredSequence(*this, 4)) {
            SetAction(kIdle);
        }
        return;
    case 546:
        CheckLedge();
        if (sequence == 1) {
            PlaceDoll(*this, 4 + skill_levels[6]);
        }
        if (sequence == 1 && sequence_time >= 50 + skill_levels[6] * 4) {
            NextSequence();
            speed.x = 0;
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            speed.x = 5;
            PlacementCost(*this);
        }
        return;
    case 547:
        AirPlacement(*this, false);
        return;
    case 548:
        AirPlacement(*this, true);
        return;
    case 550:
        FanDolls(*this, 0);
        return;
    case 551:
        FanDolls(*this, 6);
        return;
    case 560:
        CheckLedge();
        if (EnteredSequence(*this, 1)) {
            collision = kHitContact;
        }
        if (sequence == 1 && sequence_time >= 10) {
            NextSequence();
            return;
        }
        if (sequence == 2 && sequence_time >= 10) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            PlayCharacterSound(3);
            PlacementCost(*this);
        }
        return;
    case 565:
        GroundCommand(*this, false);
        return;
    case 566:
        GroundCommand(*this, true);
        return;
    case 567:
        AirCommand(*this, false);
        return;
    case 568:
        StockDoll(*this);
        return;
    case 569:
        AirCommand(*this, true);
        return;
    case 570:
        AimAtDoll(*this, false);
        return;
    case 571:
        AimAtDoll(*this, true);
        return;

    // Spell cards
    case 600:
        SingleDollSpell(*this, 850, 20);
        return;
    case 601:
        RingSpell(*this, false);
        return;
    case 602:
        CheckLedge();
        OverheadSpell(*this, false, false);
        return;
    case 652:
        if (sequence == 5) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                SetSequence(5);
                position.y = GroundHeight();
                return;
            }
        }
        OverheadSpell(*this, true, false);
        return;
    case 603:
        SingleDollSpell(*this, 853, 24);
        return;
    case 604:
        RingSpell(*this, true);
        return;
    case 605:
        CheckLedge();
        OverheadSpell(*this, false, true);
        return;
    case 606:
        MirroredSpell(*this);
        return;
    case 607:
        SpellBackground(*this);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            CastSpell(*this, -63, 150);
        }
        if (EnteredFrame(*this, 9)) {
            AngledDoll(*this, -45);
        }
        return;
    case 608:
        SpellBackground(*this);
        if (sequence == 1 && (sequence_time > 480 || input.buttons[3] > 0)) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 3)) {
            CastSpell(*this, -60, 147);
        }
        if (EnteredSequence(*this, 1)) {
            float parameters[] = {0, 0, 3};
            Spawn(858, position.x + 30 * direction, position.y + 130, direction, 1, parameters, 3);
        }
        return;
    case 609:
        CheckLedge();
        TimedSpell(*this, false);
        return;
    case 657:
        AirAngledSpell(*this);
        return;
    case 659:
        if (sequence == 5) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                SetSequence(5);
                return;
            }
        }
        TimedSpell(*this, true);
        return;
    case 610:
        SpellBackground(*this);
        if (sequence == 1 && sequence_time % 5 == 0) {
            float parameters[] = {RandomU32() % 110 - 60.0f, RandomU32() % 170 + 10.0f, 0};
            if (!sequence_time) {
                parameters[0] = 20;
                parameters[1] = 100;
            }
            if (RandomRange(100) <= 50) {
                action_data[1] = 1;
            } else {
                action_data[1] = -1;
            }
            const float x = position.x + parameters[0] * direction;
            const float y = position.y + parameters[1];
            Spawn(860, x, y, direction, action_data[1], parameters, 3);
            ++action_data[0];
        }
        if (sequence == 1 && sequence_time >= 120) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 3)) {
            CastSpell(*this, -44, 100);
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = 5;
        }
        if (sequence == 2) {
            BrakeForward(*this, 0.3f);
            if (EnteredFrame(*this, 4)) {
                collision = kNoContact;
                collision_limit = 1;
                PlayCommonSound(29);
            }
        }
        return;
    case 660:
        AirMarchSpell(*this);
        return;
    case 611:
        SpellBackground(*this);
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 3)) {
            CastAtAnchor(*this, true);
        }
        if (sequence == 1) {
            if (sequence_time % 3 == 0 && action_data[0] <= 30) {
                if (action_data[0] == 30) {
                    float parameters[] = {RandomRange(20) * 0.1f + 1,
                                          RandomRange(20) * 0.1f + 3, 0};
                    Spawn(861, position.x, position.y + 50, direction,
                          -1, parameters, 3);
                    PlayCharacterSound(3);
                    ++action_data[0];
                } else {
                    float parameters[] = {RandomRange(40) * 0.1f + 3,
                                          RandomRange(20) * 0.1f + 1, 9};
                    Spawn(861, position.x, position.y + 50, direction,
                          -1, parameters, 3);
                    ++action_data[0];
                }
            }
            if (sequence_time % 5) {
                PlayCharacterSound(40);
            }
            if (sequence_time >= 150) {
                NextSequence();
            }
        }
        return;
    case 695:
        SystemCard(*this, 7);
        return;
    case 696:
        CheckLedge();
        BrakeForward(*this, 1.5f);
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (EnteredFrame(*this, 8)) {
                speed.x = 15;
            }
            if (EnteredFrame(*this, 9)) {
                PlayCommonSound(29);
                preserve_speed = false;
            }
        }
        return;

    // Story attacks
    case 710:
        LoneDoll(*this);
        return;
    case 711:
        StoryVolley(*this);
        return;
    case 720:
        StoryShot(*this);
        return;
    case 730:
        AirRings(*this);
        return;
    case 731:
        SwitchSides(*this);
        return;
    case 740:
        TwinDolls(*this);
        return;
    case 750:
        if (sequence >= 1 && sequence <= 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                SetSequence(4);
                Stop();
                position.x = 640;
                return;
            }
        }
        if (Advance()) {
            SetAction(751);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            story_countdown = 60;
            story_countdown_start = 60;
            gravity.y = 0.5f;
            speed.y = 15;
            speed.x = (640 - position.x) / 60 * direction;
        }
        return;
    case 751:
        if (story_countdown <= 0) {
            SetAction(752);
            return;
        }
        if (Advance()) {
            SetAction(751);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            BeginStoryCard(*this, false, true);
        }
        return;
    case 752:
        FinishStoryCard(*this);
        return;
    case 770:
        if (Advance()) {
            SetAction(kStoryIdle);
        }
        if (!sequence && EnteredFrame(*this, 6)) {
            BeginStoryCard(*this, true, true);
        }
        return;
    case 771:
        if (Advance()) {
            SetAction(kStoryIdle);
        }
        if (!sequence && EnteredFrame(*this, 6)) {
            BeginStoryCard(*this, true, false);
        }
        return;
    case 795:
        if (!sequence) {
            speed.y -= 0.3f;
            if (IsLanding()) {
                PlayCommonSound(30);
                SetSequence(1);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        if (Advance()) {
            SetAction(kStoryIdle);
        }
        return;
    case 797:
        StoryEntrance(*this, false);
        return;
    case 798:
        StoryEntrance(*this, true);
        return;
    case 788:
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
