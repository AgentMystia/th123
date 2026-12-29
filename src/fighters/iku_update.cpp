#include "fighters/iku.h"

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_start.h"
#include "fighters/action_update.h"
#include "fighters/flight_update.h"
#include "fighters/iku_shots.h"
#include "fighters/iku_skills.h"
#include "fighters/iku_story.h"
#include "fighters/spell_update.h"
#include "fighters/story_motion.h"
#include "fighters/story_update.h"

namespace {

using namespace action_update;
using namespace iku_update;

__forceinline bool CanTint(const Iku& fighter) {
    return !fighter.yellow_tint_time && !fighter.rainbow_time &&
           fighter.render_mode != kGrayscale;
}

// Both spells count down during hit stop. Their cancellation checks treat
// an opponent at exactly zero differently, so keep the two tests separate.
__forceinline void UpdateSpellTimers(Iku& fighter) {
    if (fighter.hp <= 0 || fighter.opponent->hp < 0) {
        fighter.evasion_time = 0;
    }
    if (fighter.evasion_time > 0) {
        --fighter.evasion_time;
    }
    if (fighter.counter_time > 0) {
        --fighter.counter_time;
        if (fighter.opponent->hp <= 0 || fighter.hp < 0) {
            fighter.counter_time = 0;
        }
        if (CanTint(fighter)) {
            if (fighter.render_mode == kNormal) {
                fighter.render_mode = kColor;
            }
            fighter.counter_tint_angle += 8;
            fighter.mode_color.green = fighter.mode_color.red =
                static_cast<unsigned char>(64 - Cos(fighter.counter_tint_angle) * 64);
        }
    } else if (CanTint(fighter) && fighter.render_mode != kNormal) {
        fighter.render_mode = kNormal;
    }
}

__forceinline void Evade(Iku& fighter) {
    if (fighter.evasion_time > 0) {
        fighter.strike_immunity = 2;
    }
}

__forceinline void AirDash(Iku& fighter, bool back) {
    if (!back) {
        fighter.action_data[0] = 0;
    }
    fighter.SetHorizontalSpeed(back ? -9 : 9);
    fighter.speed.y = 3;
    fighter.gravity.y = 0.35f;
    if (back) {
        BackDashBurst(fighter, 120);
    } else {
        DashBurst(fighter, 80, 110);
    }
}

__forceinline void HighJump(Iku& fighter, float x, float y) {
    if (fighter.IsGrounded() || fighter.speed.y > 0) {
        Evade(fighter);
        fighter.graze_time = 2;
    }
    if (fighter.sequence > 0) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.speed.y < -20) {
            fighter.speed.y = -20;
        }
    }
    if (fighter.sequence == 1 && fighter.speed.y < 4) {
        fighter.SetSequence(2);
    }
    fighter.Advance();
    if (EnteredSequence(fighter, 1)) {
        fighter.SetHorizontalSpeed(x);
        fighter.speed.y = y;
        fighter.gravity.y = 0.5f;
        fighter.preserve_speed = false;
        fighter.CreateEffect(63, fighter.position.x, fighter.position.y, fighter.direction, 1);
    }
}

__forceinline void RecoverPose(Iku& fighter, short pose) {
    fighter.action_data[0] = fighter.frame;
    if (fighter.direction == 1) {
        if (fighter.position.x > fighter.opponent->position.x) {
            fighter.direction = -fighter.direction;
            fighter.speed.x = -fighter.speed.x;
            fighter.SetSequence(pose);
            fighter.SetFrame(fighter.action_data[0]);
        } else {
            fighter.SetSequence(pose);
            fighter.SetFrame(fighter.action_data[0]);
        }
    } else {
        if (fighter.position.x < fighter.opponent->position.x) {
            fighter.direction = -fighter.direction;
            fighter.speed.x = -fighter.speed.x;
            fighter.SetSequence(pose);
            fighter.SetFrame(fighter.action_data[0]);
        } else {
            fighter.SetSequence(pose);
            fighter.SetFrame(fighter.action_data[0]);
        }
    }
}

// Forward, vertical and backward flight use different recovery sequences.
// Preserve the frame when braking halfway through a change of pose.
__forceinline void RecoverFlight(Iku& fighter) {
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        flight_update::Recover(fighter, 9, 9);
    }
    if (fighter.sequence == 3) {
        RecoverPose(fighter, 9);
    }
    if (fighter.sequence == 4 || fighter.sequence == 5) {
        flight_update::Recover(fighter, 10, 10);
    }
    if (fighter.sequence == 6 || fighter.sequence == 7) {
        flight_update::Recover(fighter, 11, 11);
    }
    if (fighter.sequence == 8) {
        RecoverPose(fighter, 11);
    }
}

__forceinline bool RisingCounter(Iku& fighter) {
    fighter.speed.x = fighter.action_values[0] * 0.3f;
    fighter.speed.y = fighter.action_values[0];
    fighter.action_values[0] -= 1;
    if (fighter.action_values[0] <= 4) {
        fighter.action_values[0] = 4;
    }
    if (fighter.collision_limit > 0 && fighter.collision != AttackObject::kNoContact &&
        ++fighter.action_data[0] >= 4) {
        fighter.collision = AttackObject::kNoContact;
        fighter.action_data[0] = 0;
    }
    if (fighter.sequence_time >= 15) {
        fighter.NextSequence();
        fighter.gravity.y = 0.6f;
        return true;
    }
    return false;
}

enum SpellType { kStraight, kPiercing };

__forceinline void DirectSpell(Iku& fighter, ShotHeight stance, SpellType spell) {
    fighter.SetSpellBackground(2, 2);
    AdvanceOrIdle(fighter);
    if (stance == kAirShot && EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 4)) {
            CastWithTimeStop(fighter, 0, stance == kAirShot ? 160 : 155);
        }
        if (EnteredFrame(fighter, 6)) {
            fighter.collision = AttackObject::kHitContact;
            fighter.PlayCharacterSound(spell == kPiercing ? 51 : 50);
            float shot[3];
            shot[0] = 0;
            shot[1] = spell == kPiercing ? 3 : 25;
            shot[2] = spell == kPiercing ? 4 : 0;
            fighter.Spawn(spell == kPiercing ? 861 : 850,
                          fighter.position.x + 130 * fighter.direction,
                          fighter.position.y + (stance == kAirShot ? 145 : 140),
                          fighter.direction, 1, shot, 3);
        }
        if (stance == kAirShot && EnteredFrame(fighter, 9)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void StormWave(Iku& fighter, bool reverse) {
    fighter.PlayCharacterSound(14);
    float shot[3];
    shot[0] = static_cast<float>(RandomRange(360));
    shot[1] = 12;
    shot[2] = 0;
    fighter.Spawn(860, fighter.position.x, fighter.position.y + 275,
                  reverse ? -fighter.direction : fighter.direction, 1, shot, 3);
    shot[2] = 5;
    fighter.Spawn(860, fighter.position.x, fighter.position.y + 275, -fighter.direction, 1, shot,
                  3);
    shot[2] = 6;
    fighter.Spawn(860, fighter.position.x, fighter.position.y + 275, -fighter.direction, 1, shot,
                  3);
}

__forceinline void StormSpell(Iku& fighter, ShotHeight stance) {
    fighter.SetSpellBackground(2, 2);
    if (stance == kGroundShot) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 20 == 0) {
            StormWave(fighter, false);
        }
        if (fighter.sequence_time % 20 == 10) {
            StormWave(fighter, true);
        }
        if (fighter.sequence_time >= 120) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.Advance()) {
        if (stance == kAirShot) {
            fighter.SetAction(Character::kFalling);
            fighter.gravity.y = 0.5f;
            return;
        }
        fighter.SetAction(Character::kIdle);
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, stance == kAirShot ? 3 : 4)) {
            CastWithTimeStop(fighter, -20, 180);
        }
        if (EnteredFrame(fighter, stance == kAirShot ? 5 : 6)) {
            float shot[3];
            shot[0] = static_cast<float>(RandomRange(360));
            shot[1] = 0;
            shot[2] = 4;
            fighter.Spawn(860, fighter.position.x, fighter.position.y + 275, fighter.direction, 1,
                          shot, 3);
        }
    }
}

} // namespace

void Iku::Update() {
    using namespace action_update;
    using namespace iku_update;

    center_x = 0;
    center_y = 117;
    UpdateSpellTimers(*this);
    GuardEffect(*this, 71, 137, 58, 87, 43, 136);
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
        SetHorizontalSpeed(2.5f);
        break;
    case kWalkBack:
        CheckLedge();
        SetHorizontalSpeed(-3);
        break;
    case kJump:
        Jump(*this, 0, 12, 0.35f);
        return;
    case kJumpForward:
        Jump(*this, 3.5f, 11, 0.35f);
        return;
    case kJumpBack:
        Jump(*this, -3.5f, 11, 0.35f);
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
        if (sequence == 0 || sequence == 2) {
            CheckLedge();
        }
        if (sequence == 1 && sequence_time >= 40) {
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
        if (EnteredSequence(*this, 1)) {
            speed.x = 14.5f;
        }
        return;
    case 198:
        if (sequence == 0 || sequence == 2) {
            CheckLedge();
        }
        if (sequence == 1 && sequence_time >= 40) {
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
        if (EnteredSequence(*this, 1)) {
            speed.x = -14.5f;
        }
        return;
    case kLastWakeup:
        CheckLedge();
        if (FinishWakeup(*this)) {
            return;
        }
        if (sequence == 0 && frame == 5 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        return;

    // Dashes and jump cancels
    case kDashForward:
        Evade(*this);
        CheckLedge();
        preserve_speed = true;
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
            if ((direction * input.horizontal <= 0 && action_data[0] > 1) || action_data[0] > 45) {
                SetAction(kDashStop);
                return;
            }
        }
        if (sequence == 0 && frame == 2 && !frame_time) {
            SetHorizontalSpeed(8.5f);
            DashBurst(*this, 80, 80);
        }
        return;
    case kDashBack:
        if (evasion_time > 0 && sequence < 3) {
            strike_immunity = 2;
        }
        if (sequence == 0 || sequence == 3) {
            CheckLedge();
        }
        if (sequence == 3) {
            speed.x += 1;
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
            SetAction(kIdle);
            speed.x = 0;
            return;
        }
        if (EnteredSequence(*this, 1)) {
            ++action_data[0];
            SetHorizontalSpeed(-8.5f);
            speed.y = 4;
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
        Evade(*this);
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
            SetAction(kLand);
            return;
        }
        Evade(*this);
        if (sequence < 3) {
            DashDust(*this, true);
        }
        Advance();
        if (sequence == 0 && EnteredFrame(*this, 2)) {
            AirDash(*this, true);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;
    case kDashStop:
        CheckLedge();
        BrakeSlide(*this, 0.35f);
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
        HighJump(*this, 0, 18.5f);
        return;
    case kJumpCancelForward:
    case 221:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        HighJump(*this, 7, 15);
        return;
    case kJumpCancelBack:
    case kEscapeDownBack:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        HighJump(*this, -7, 15);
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
        HighJump(*this, 2, 17.5f);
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
        HighJump(*this, 8, 15);
        return;

    // Flight and guard escapes
    case kFlight:
        if (Advance()) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            PlayCommonSound(31);
            if (action_values[1] >= 135 || action_values[1] <= -135) {
                SetSequence(6);
                return;
            }
            if (action_values[1] > 45 || action_values[1] < -45) {
                SetSequence(4);
                return;
            }
        }
        if (EnteredSequence(*this, 9)) {
            SetSequence(5);
        }
        if (EnteredSequence(*this, 10)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 11)) {
            SetAction(kFalling);
            return;
        }
        flight_update::ReadDirection(*this);
        if (sequence == 9 || sequence == 10 || sequence == 11) {
            speed.y -= gravity.y;
        } else {
            Evade(*this);
        }
        if (sequence > 0 && sequence < 9) {
            flight_update::Steer(*this, 2.5f, 3, true);
            if (weather == kFreeGuardEscape) {
                SpendSpirit(4, 1);
            } else {
                SpendSpirit(8, 1);
            }

            // The return trip has a narrower threshold to prevent flicker.
            if (sequence == 1 || sequence == 2) {
                if (action_values[1] > 60 || action_values[1] < -60) {
                    SetSequence(3);
                    return;
                }
            }
            if (sequence == 4 || sequence == 5) {
                if (action_values[1] <= 45 && action_values[1] >= -45) {
                    SetSequence(1);
                    return;
                }
                if (action_values[1] >= 135 || action_values[1] <= -135) {
                    SetSequence(6);
                    return;
                }
            }
            if (sequence == 6 || sequence == 7) {
                if (action_values[1] < 120 && action_values[1] > -120) {
                    SetSequence(8);
                    return;
                }
            }
            if (flight_update::CanRecover(*this, 10)) {
                RecoverFlight(*this);
                return;
            }
        }
        if (IsLanding()) {
            position.y = GroundHeight();
            speed.y = 0;
            gravity.y = 0;
            if (sequence < 9) {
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
    case action_start::kAlternateFlight: // Flight aimed at the opponent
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
            flight_update::Steer(*this, 1, 3);
            action_values[0] += 0.3f;
            if (action_values[0] > 10) {
                action_values[0] = 10;
            }
            if (weather == kFreeGuardEscape) {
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
        HighJump(*this, 0, 18.5f);
        return;
    case kEscapeForward:
        CheckLedge();
        preserve_speed = true;
        Evade(*this);
        Advance();
        if (sequence == 1) {
            DashDust(*this, false);
            ++action_data[0];
            if ((direction * input.horizontal <= 0 && action_data[0] > 11) ||
                action_data[0] > 45) {
                SetAction(kDashStop);
                return;
            }
        }
        if (sequence == 0 && frame == 2 && !frame_time) {
            SetHorizontalSpeed(4.25f);
            DashBurst(*this, 80, 80);
        }
        return;
    case kEscapeBack:
        if (evasion_time > 0 && sequence < 3) {
            strike_immunity = 2;
        }
        if (sequence == 0 || sequence == 3) {
            CheckLedge();
        }
        if (sequence == 3) {
            speed.x += 1;
            if (speed.x > 0) {
                speed.x = 0;
            }
        }
        if (!IsGrounded()) {
            DashDust(*this, true);
        }
        if (sequence == 1 || sequence == 2) {
            speed.y -= 0.5f;
            if (IsLanding()) {
                speed.y = 0;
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
            ++action_data[0];
            SetHorizontalSpeed(-8.5f);
            speed.y = 4;
            BackDashBurst(*this, 80);
        }
        return;
    case kEscapeAirBack:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(kLand);
            return;
        }
        Evade(*this);
        if (frame <= 7) {
            DashDust(*this, true);
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-7.5f);
            speed.y = 3.5f;
            gravity.y = 0.45f;
            BackDashBurst(*this, 120);
        }
        return;
    case kEscapeAirForward:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(kLand);
            return;
        }
        Evade(*this);
        if (sequence == 2) {
            DashDust(*this, false);
        }
        if (Advance()) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            AirDash(*this, false);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;

    // Ground and air strikes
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
            SleeveTrail(*this, 6, 96, 129);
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
            speed.x = 10;
        }
        if (EnteredFrame(*this, 4)) {
            SleeveBurst(*this, 155, 9);
            PlayCommonSound(28);
            preserve_speed = false;
        }
        return;
    case 302:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (!input.buttons[0]) {
            charging = 0;
        }
        if (sequence == 0) {
            BrakeSleeve(*this);
        }
        if (sequence == 1) {
            BrakeSleeve(*this);
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 3)) {
                if (charging) {
                    ChargeFlash(*this, 155);
                    return;
                }
                speed.x = 10;
            }
            if (EnteredFrame(*this, 5)) {
                PlayCommonSound(29);
                SleeveBurst(*this, 125, 11);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                speed.x = 12;
            }
            if (EnteredFrame(*this, 3)) {
                PlayCommonSound(29);
                SleeveBurst(*this, 125, 11);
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
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(28);
        }
        return;
    case 304:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (!input.buttons[0]) {
            charging = 0;
        }
        BrakeForward(*this, 0.5f);
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kCrouching);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 3) && charging == 1) {
                ChargeFlash(*this, 88);
                return;
            }
            if (EnteredFrame(*this, 4)) {
                speed.x = 15;
                PlayCommonSound(29);
            }
            if (EnteredFrame(*this, 5)) {
                speed.x = 7.5f;
                SleeveTrail(*this, 10);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 2)) {
                speed.x = 25;
                PlayCommonSound(29);
            }
            if (EnteredFrame(*this, 3)) {
                speed.x = 10;
                SleeveBurst(*this, 155, 10);
            }
        }
        return;
    case 305:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame >= 4) {
            BrakeForward(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            PlayCommonSound(29);
            SleeveBurst(*this, 155, 9);
        }
        return;
    case 306:
        speed.y -= gravity.y;
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            gravity.y = 0;
            speed.y = 0;
            return;
        }
        AdvanceOrFall(*this);
        if (sequence == 0 && frame == 4 && !frame_time) {
            SleeveTrail(*this, 9);
            PlayCommonSound(28);
        }
        return;
    case 307:
        if (!input.buttons[0]) {
            charging = 0;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 2)) {
                speed.x = 3;
                speed.y = 5;
                gravity.y = 0.3f;
            }
            if (EnteredFrame(*this, 3)) {
                SleeveTrail(*this, 7);
            }
            if (EnteredFrame(*this, 4)) {
                PlayCommonSound(29);
            }
            if (EnteredFrame(*this, 7)) {
                gravity.y = 0.6f;
            }
        }
        return;
    case 308:
        if (!input.buttons[0]) {
            charging = 0;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 3)) {
                SleeveTrail(*this, 8);
            }
            if (EnteredFrame(*this, 4)) {
                PlayCommonSound(29);
            }
            if (EnteredFrame(*this, 7)) {
                gravity.y = 0.6f;
            }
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
        if (sequence == 1 && RisingCounter(*this)) {
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            action_values[0] = 15;
            gravity.y = 0;
            PlayCommonSound(29);
        }
        return;
    case 310:
        UpdateRushContact(*this, 15);
        if (sequence == 2) {
            speed.y -= gravity.y;
            if (position.y + speed.y <= GroundHeight() && speed.y < 0) {
                speed.y = 0;
                position.y = GroundHeight();
                SetAction(kFalling);
                return;
            }
        }
        AdvanceOrFall(*this);
        return;
    case 320:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (frame > 1) {
            BrakeForward(*this, 2);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 5)) {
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
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(28);
            preserve_speed = false;
        }
        if (frame == 7 && input.buttons[0] > 0) {
            SetAction(322);
        }
        return;
    case 322:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        BrakeForward(*this, 0.5f);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(29);
        }
        return;
    case 323:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame > 5) {
            BrakeForward(*this, 3);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(29);
            speed.x = 15;
            preserve_speed = false;
        }
        if (EnteredFrame(*this, 6)) {
            SleeveTrail(*this, 5, 166, 137);
        }
        if (EnteredFrame(*this, 7)) {
            speed.x = 0;
        }
        return;

    // Projectile attacks
    case 400:
        StandingFan(*this, kSoundBeforeCost);
        return;
    case 401:
        StandingFan(*this, kSoundAfterCost);
        return;
    case 402:
        CheckLedge();
        if (!input.buttons[1]) {
            charging = 0;
        }
        if (Advance()) {
            SetAction(kCrouching);
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kCrouching);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 4) && charging) {
                CreateEffect(62, position.x - 30 * direction, position.y + 70, direction, 1);
                NextSequence();
            }
            if (EnteredFrame(*this, 7)) {
                FireFan(*this, false, kSoundAfterCost, 55, 85, 12, 12, 36);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 4)) {
            FireFan(*this, true, kSoundAfterCost, 55, 85, 10, 10, 50);
        }
        return;
    case 404:
        if (sequence == 2) {
            CheckLedge();
        }
        if (!input.buttons[1]) {
            charging = 0;
        }
        speed.y -= gravity.y;
        if (sequence < 2 && IsLanding()) {
            SetSequence(2);
            position.y = GroundHeight();
            Stop();
            return;
        }
        AirFan(*this, kSoundAfterCost);
        return;
    case 406:
        if (sequence == 2) {
            CheckLedge();
        }
        if (!input.buttons[1]) {
            charging = 0;
        }
        speed.y -= gravity.y;
        if (sequence < 2 && IsLanding()) {
            SetSequence(2);
            position.y = GroundHeight();
            Stop();
            return;
        }
        AirFan(*this, kSoundBeforeCost);
        return;
    case 408:
        CheckLedge();
        if (frame >= 7) {
            speed.x -= 0.75f;
        }
        if (speed.x < 0) {
            speed.x = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 6)) {
            SleeveTrail(*this, 4, 166, 137);
            PlayCommonSound(29);
            preserve_speed = false;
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
        BoltShot(*this, kGroundShot, kSingleBolt);
        return;
    case 411:
        BoltShot(*this, kGroundShot, kSpreadBolts);
        return;
    case 412:
        if ((sequence == 0 && frame >= 2) || sequence == 1) {
            speed.y -= gravity.y;
            speed.x -= 0.1f;
            if (speed.x < 1) {
                speed.x = 1;
            }
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(2);
                return;
            }
        } else {
            CheckLedge();
        }
        AdvanceOrIdle(*this);
        if (sequence == 0) {
            if (EnteredFrame(*this, 2)) {
                speed.x = 6;
                speed.y = 6;
                gravity.y = 0.2f;
            }
            if (EnteredFrame(*this, 9)) {
                StartBolt(*this, false, 16);
                float shot[3];
                shot[0] = -20;
                shot[1] = 13;
                shot[2] = 0;
                Spawn(802, position.x + 75 * direction, position.y + 168, direction, 1, shot, 3);
                for (int angle = 0; angle < 360; angle += 60) {
                    shot[0] = angle + 30.0f + RandomRange(30);
                    shot[1] = 15;
                    shot[2] = 2;
                    if (shot[0] >= 0 && shot[0] <= 180) {
                        Spawn(802, position.x, GroundHeight(), direction, 1, shot, 3);
                    } else {
                        Spawn(802, position.x, GroundHeight(), direction, -1, shot, 3);
                    }
                }
            }
        }
        return;
    case 414:
        BoltShot(*this, kAirShot, kSingleBolt);
        return;
    case 415:
        BoltShot(*this, kAirShot, kSpreadBolts);
        return;
    case 416:
        if (!AdvanceBolt(*this, kAirShot)) {
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 3) && charging) {
                CreateEffect(62, position.x - 47 * direction, position.y + 132, direction, 1);
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 4)) {
                StartBolt(*this, false);
                float shot[3];
                RisingBolt(*this, shot, 30, 62, 114);
            }
            if (EnteredFrame(*this, 7)) {
                gravity.y = 0.5f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 2)) {
                StartBolt(*this, false);
                float shot[3];
                RisingBolt(*this, shot, 30, 62, 114);
                RisingBolt(*this, shot, 50, 62, 114);
            }
            if (EnteredFrame(*this, 6)) {
                gravity.y = 0.5f;
            }
        }
        return;
    case 417:
        if (!AdvanceBolt(*this, kAirShot)) {
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 3) && charging) {
                CreateEffect(62, position.x - 47 * direction, position.y + 132, direction, 1);
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 4)) {
                StartBolt(*this, false);
                float shot[3];
                RisingBolt(*this, shot, 50, 46, 106);
            }
            if (EnteredFrame(*this, 7)) {
                gravity.y = 0.5f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 2)) {
                StartBolt(*this, false);
                float shot[3];
                RisingBolt(*this, shot, 50, 46, 106);
                RisingBolt(*this, shot, 70, 46, 106);
            }
            if (EnteredFrame(*this, 6)) {
                gravity.y = 0.5f;
            }
        }
        return;
    case 418:
        if (sequence == 2) {
            CheckLedge();
        }
        if (IsGrounded()) {
            speed.x -= 0.5f;
        }
        if (speed.x < 0) {
            speed.x = 0;
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
        }
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetSequence(2);
            return;
        }
        AdvanceOrIdle(*this);
        if (sequence == 0) {
            if (EnteredFrame(*this, 2)) {
                speed.x = 7.5f;
                speed.y = 5;
                gravity.y = 0.3f;
            }
            if (EnteredFrame(*this, 8)) {
                SleeveTrail(*this, 8);
            }
            if (EnteredFrame(*this, 9)) {
                PlayCommonSound(29);
            }
        }
        return;

    // Skills
    case 500:
        SleeveRush(*this, 10, 5);
        return;
    case 501:
        SleeveRush(*this, 15, 10);
        return;
    case 505:
        OrbShot(*this, 1, 120, 0);
        return;
    case 506:
        OrbShot(*this, 2, 195, 3);
        return;
    case 510:
        LightningDash(*this, false);
        return;
    case 511:
        LightningDash(*this, true);
        return;
    case 520:
        LightningPillar(*this, true);
        return;
    case 521:
        LightningPillar(*this, false);
        return;
    case 525:
        ElectricWave(*this, kGroundShot, 0);
        return;
    case 526:
        ElectricWave(*this, kGroundShot, 6);
        return;
    case 527:
        ElectricWave(*this, kAirShot, 0);
        return;
    case 528:
        ElectricWave(*this, kAirShot, 6);
        return;
    case 530:
        ElectricThrow(*this, false);
        return;
    case 531:
        ElectricThrow(*this, true);
        return;
    case 540:
        Thunderbolt(*this, false);
        return;
    case 541:
        Thunderbolt(*this, true);
        return;
    case 545:
        LightningPair(*this, 0);
        return;
    case 546:
        LightningPair(*this, 1);
        return;
    case 547:
        if (sequence == 2) {
            CheckLedge();
        }
        skill_index = 2;
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (position.y + speed.y <= GroundHeight() && speed.y < 0) {
                Stop();
                SetSequence(2);
                position.y = GroundHeight();
                return;
            }
        }
        if (sequence <= 1 && !input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 8) && charging == 1) {
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 6)) {
                collision = kHitContact;
                PlayCharacterSound(7);
                speed.x = -4;
                speed.y = 8;
                gravity.y = 0.5f;
                Spawn(816, position.x + 30 * direction, position.y + 62, direction, 1, 0, 0);
                SpendSpirit(200, 120);
                GainCardGauge(50);
            }
        }
        return;
    case 550:
        ElectricField(*this, false);
        return;
    case 551:
        ElectricField(*this, true);
        return;
    case 560:
        GroundLightning(*this, 1);
        return;
    case 561:
        GroundLightning(*this, 2);
        return;
    case 562:
        if (sequence == 2) {
            CheckLedge();
        }
        skill_index = 3;
        if (!input.buttons[1]) {
            charging = 0;
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(2);
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1) || EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        FireLightning(*this, kAirShot, 1);
        return;
    case 563:
        if (sequence == 2) {
            CheckLedge();
        }
        skill_index = 3;
        if (!input.buttons[2]) {
            charging = 0;
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(2);
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1) || EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        FireLightning(*this, kAirShot, 2);
        return;
    case 565:
        CheckLedge();
        AdvanceVolley(*this, 1);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 5) && charging) {
                CreateEffect(62, position.x, position.y + 150, direction, 1);
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 6)) {
                ReleaseVolley(*this, 1);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 2)) {
                ReleaseVolley(*this, 1);
            }
        }
        return;
    case 566:
        CheckLedge();
        AdvanceVolley(*this, 2);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 5) && charging) {
                CreateEffect(62, position.x, position.y + 150, direction, 1);
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 6)) {
                ReleaseVolley(*this, 2);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 2)) {
                ReleaseVolley(*this, 2);
            }
        }
        return;
    case 567:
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
        AdvanceVolley(*this, 1);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 5) && charging) {
                CreateEffect(62, position.x, position.y + 150, direction, 1);
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 6)) {
                ReleaseVolley(*this, 1);
            }
            if (EnteredFrame(*this, 10)) {
                gravity.y = 0.6f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 2)) {
                ReleaseVolley(*this, 1);
            }
            if (EnteredFrame(*this, 6)) {
                gravity.y = 0.6f;
            }
        }
        return;
    case 568:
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
        AdvanceVolley(*this, 2);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 5) && charging) {
                CreateEffect(62, position.x, position.y + 150, direction, 1);
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 6)) {
                ReleaseVolley(*this, 2);
            }
            if (EnteredFrame(*this, 10)) {
                gravity.y = 0.6f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 2)) {
                ReleaseVolley(*this, 2);
            }
            if (EnteredFrame(*this, 6)) {
                gravity.y = 0.6f;
            }
        }
        return;
    case 570:
        WindShot(*this, kGroundShot, 2);
        return;
    case 571:
        WindShot(*this, kGroundShot, -2);
        return;
    case 572:
        WindShot(*this, kAirShot, 2);
        return;
    case 573:
        WindShot(*this, kAirShot, -2);
        return;
    case 599:
        if (action_data[0] > 0 && frame < 7 && action_data[0] < 12) {
            float spark[3];
            action_data[2] = static_cast<short>(RandomU32() % 35);
            spark[0] = static_cast<float>(-20 - action_data[2]);
            spark[1] = static_cast<short>(RandomU32() % 5 + 10);
            spark[2] = 0;
            Spawn(807, position.x + (action_data[0] + 1) * direction * 20, position.y, direction, 1,
                  spark, 3);
            spark[0] = static_cast<float>(RandomU32() % 360);
            spark[1] = 0;
            spark[2] = 1;
            Spawn(801, position.x + (action_data[0] + 1) * direction * 20, position.y, direction, 1,
                  spark, 3);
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

    // Spells
    case 600:
        CheckLedge();
        DirectSpell(*this, kGroundShot, kStraight);
        return;
    case 601:
        SetSpellBackground(2, 2);
        CheckLedge();
        if (sequence == 0 && frame >= 7) {
            speed.x -= 0.75f;
            if (frame <= 11) {
                if (speed.x < 1) {
                    speed.x = 1;
                }
            } else if (speed.x < 0) {
                speed.x = 0;
            }
            if (collision != kNoContact) {
                ++action_data[0];
                if (collision_limit > 0 && action_data[0] >= 3) {
                    action_data[0] = 0;
                    collision = kNoContact;
                }
            }
        }
        AdvanceOrIdle(*this);
        if (sequence == 0) {
            if (EnteredFrame(*this, 4)) {
                CastWithTimeStop(*this, -40, 190);
            }
            if (EnteredFrame(*this, 8)) {
                Spawn(851, position.x + 130 * direction, position.y + 125, direction, 1, 0, 0);
            }
            if (EnteredFrame(*this, 7)) {
                speed.x = 20;
                PlayCharacterSound(10);
                float spark[3];
                DrawSparks(*this, spark, 55, 20, 45);
            }
        }
        return;
    case 602:
        SetSpellBackground(2, 2);
        CheckLedge();
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            sequence_time = 0;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 4)) {
                CastWithTimeStop(*this, 58, 85);
            }
            DropLightning(*this, true);
        }
        if (sequence == 1) {
            if (sequence_time % 6 == 0) {
                float bolt[3];
                bolt[0] = 0;
                bolt[1] = 0;
                bolt[2] = 5;
                // The subtraction takes place before conversion to float.
                Spawn(852, position.x + (RandomRange(400) - 200), position.y + RandomRange(500),
                      direction, 1, bolt, 3);
            }
            if (sequence_time >= 60) {
                NextSequence();
            }
        }
        return;
    case 603:
        SetSpellBackground(2, 2);
        CheckLedge();
        if (sequence == 1 && sequence_time >= 32) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            sequence_time = 0;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 4)) {
                CastWithTimeStop(*this, 60, 85);
            }
            if (EnteredFrame(*this, 12)) {
                PlayCharacterSound(23);
                float bolt[3];
                bolt[0] = 0;
                bolt[1] = 0;
                bolt[2] = 0;
                Spawn(853, position.x, position.y + 360, direction, 1, bolt, 3);
            }
        }
        return;
    case 606:
        SetSpellBackground(2, 2);
        CheckLedge();
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 4)) {
                CastWithTimeStop(*this, 0, 155);
            }
            if (EnteredFrame(*this, 7)) {
                float shot[3];
                shot[0] = 0;
                shot[1] = 20;
                shot[2] = 0;
                Spawn(856, position.x + 99 * direction, position.y + 145, direction, 1, shot, 3);
                collision = kHitContact;
                PlayCharacterSound(13);
            }
        }
        return;
    // Evasion starts on completion. The counter starts on entry to sequence 1.
    case 607:
        SetSpellBackground(2, 2);
        CheckLedge();
        if (sequence == 0 && EnteredFrame(*this, 3)) {
            CastWithTimeStop(*this, 12, 138);
        }
        if (Advance()) {
            SetAction(kIdle);
            float aura[3];
            aura[0] = 0;
            aura[1] = 0;
            aura[2] = 0;
            Spawn(857, position.x, position.y, direction, 1, aura, 3);
            evasion_time = 900;
            PlayCharacterSound(16);
        }
        return;
    case 608:
        SetSpellBackground(2, 2);
        if (sequence <= 3) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetAction(kLand);
                Stop();
                position.y = GroundHeight();
                return;
            }
        }
        if (Advance()) {
            SetAction(kFalling);
            return;
        }
        if (!sequence_time && !frame_time && !frame && sequence == 1) {
            float spark[3];
            spark[0] = 0;
            spark[1] = 0.25f;
            spark[2] = 0;
            Spawn(858, position.x, position.y, direction, 1, spark, 3);
            counter_time = 600;
            counter_tint_angle = 0;
            PlayCharacterSound(16);
            for (int angle = 0; angle < 360; angle += 30) {
                spark[0] = static_cast<float>(RandomRange(20)) + angle;
                spark[1] = 12;
                spark[2] = 2;
                Spawn(815, position.x, position.y, direction, 1 - 2 * (Sin(-spark[0]) > 0), spark,
                      3);
            }
        }
        if (sequence == 0) {
            if (!frame_time && frame == 3) {
                CastWithTimeStop(*this, -20, 180);
            }
        }
        if (!sequence_time && !frame_time && !frame && sequence == 3) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 3) {
            speed.x -= 0.5f;
            if (speed.x < 0) {
                speed.x = 0;
            }
            if (!frame_time && frame == 5) {
                PlayCommonSound(29);
                SleeveBurst(*this, 125, 11);
            }
        }
        if (!sequence_time && !frame_time && !frame && sequence == 4) {
            SetAction(kIdle);
            return;
        }
        if (!sequence_time && !frame_time && !frame && sequence == 5) {
            action_values[0] = 15;
            gravity.y = 0;
            PlayCommonSound(29);
        }
        if (sequence == 5) {
            RisingCounter(*this);
        }
        return;
    case 609:
        SetSpellBackground(2, 2);
        CheckLedge();
        if (sequence == 1 && sequence_time >= 20) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            float cloud[3];
            cloud[0] = 0;
            cloud[1] = 0;
            cloud[2] = 1;
            Spawn(859, position.x, position.y + 100, direction, -1, cloud, 3);
            cloud[2] = 2;
            Spawn(859, position.x, position.y + 100, direction, -1, cloud, 3);
            PlayCharacterSound(13);
        }
        if (sequence == 0 && EnteredFrame(*this, 3)) {
            CastWithTimeStop(*this, -20, 180);
        }
        return;
    case 610:
        StormSpell(*this, kGroundShot);
        return;
    case 611:
        CheckLedge();
        DirectSpell(*this, kGroundShot, kPiercing);
        return;
    case 650:
        if (sequence == 1) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(1);
                return;
            }
        }
        DirectSpell(*this, kAirShot, kStraight);
        return;
    case 660:
        StormSpell(*this, kAirShot);
        return;
    case 661:
        if (sequence == 1) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(1);
                return;
            }
        }
        DirectSpell(*this, kAirShot, kPiercing);
        return;
    case 695:
        SystemCard(*this, 9);
        return;
    case 696:
        CheckLedge();
        if (speed.x > 0) {
            BrakeForward(*this, 0.85f);
        }
        AdvanceOrIdle(*this);
        if (sequence == 0) {
            if (EnteredFrame(*this, 3)) {
                speed.x = 15;
            }
            if (EnteredFrame(*this, 4)) {
                PlayCommonSound(29);
            }
        }
        return;

    // Story attacks and scripted entrances
    case 710:
        StoryAttack(*this);
        if (sequence == 0 && EnteredFrame(*this, 7)) {
            float shot[3];
            shot[0] = 0;
            shot[1] = 0;
            shot[2] = 5;
            Spawn(900, position.x + 99 * direction, position.y + 145, direction, 1, shot, 3);
            PlayCharacterSound(13);
        }
        return;
    case 720:
        StoryAttack(*this);
        if (sequence == 1 && sequence_time >= 120) {
            NextSequence();
            return;
        }
        if (EnteredSequence(*this, 1)) {
            sequence_time = 0;
            float shot[3];
            shot[0] = 0;
            shot[1] = static_cast<float>(counters[4]);
            shot[2] = 0;
            Spawn(910, position.x, position.y, direction, 1, shot, 3);
            DrawSparks(*this, shot, 0, 25);
        }
        return;
    case 730:
        if (sequence == 2 || sequence == 3) {
            speed.y -= gravity.y;
        }
        if (sequence == 5 && sequence_time >= 60) {
            NextSequence();
            return;
        }
        if (sequence == 7 || sequence == 8) {
            AccelerateTowardOpponent(*this, false);
        }
        if (sequence == 9 || sequence == 10) {
            AccelerateTowardOpponent(*this, true);
            if (speed.x > 0) {
                SetSequence(7);
                return;
            }
        }
        if (action_data[2] >= 360 && sequence <= 10) {
            SetAction(704);
            gravity.y = 0.2f;
            return;
        }
        StoryAttack(*this);
        if (EnteredSequence(*this, 1)) {
            speed.y = 10;
            gravity.y = 0.5f;
            speed.x = 4.0f - RandomRange(8);
        }
        if (EnteredSequence(*this, 4)) {
            Stop();
        }
        if (EnteredSequence(*this, 5)) {
            StoryWaves(*this);
        }
        if (EnteredSequence(*this, 7)) {
            TurnKeepingSpeed();
        }
        return;
    case 740:
        switch (sequence) {
        case 1:
        case 2:
        case 3:
            if (++action_data[0] >= 60) {
                SetSequence(4);
                story_card_captured = true;
                ShowStoryCard(-1);
                SetSpellBackground(2, -1);
                RestoreHealth();
                PlayCommonSound(23);
                Stop();
                strike_immunity = 60;
                projectile_immunity = 60;
                return;
            }
            strike_immunity = 2;
            projectile_immunity = 2;
            speed.y -= gravity.y;
            break;
        }
        // Advance twice on this path. Entry to sequence 5 resets the timer
        // between the two steps.
        story::AdvanceStory(*this);
        if (EnteredSequence(*this, 1)) {
            if (position.x >= 640) {
                direction = -1;
            } else {
                direction = 1;
            }
            speed.x = Abs(640 - position.x) / 60;
            speed.y = 10;
            gravity.y = 0.25f;
            action_data[0] = 0;
        }
        if (EnteredSequence(*this, 5)) {
            action_data[0] = 0;
            action_data[2] = 0;
            sequence_time = 0;
            Advance();
            return;
        }
        break;
    case 770:
        story::ShowCard(*this, 10);
        return;
    case 780:
        if (sequence <= 3) {
            ++action_data[3];
            action_data[4] = static_cast<short>(action_data[4] * 0.95f);
            if (action_data[3] <= 180) {
                action_data[1] += 2;
                position.y = action_data[4] + 100 + Sin(static_cast<float>(action_data[1])) * 20;
            } else if (action_data[0] < 3) {
                action_data[1] += 2;
                position.y = 100 + Sin(static_cast<float>(action_data[1])) * 20;
            } else {
                action_data[1] += 2;
                position.y -= 1;
                if (position.y <= GroundHeight()) {
                    Stop();
                    position.y = GroundHeight();
                    SetAction(kStoryIdle);
                    position.x = 800;
                }
            }
            action_values[0] += 2;
            position.x = 800 + Cos(action_values[0]) * action_values[1];
            if (sequence == 1 && Sin(action_values[0]) * direction > 0) {
                NextSequence();
                return;
            }
            if (sequence == 3 && Sin(action_values[0]) * direction < 0) {
                SetSequence(0);
                return;
            }
            if (action_data[0] > 0) {
                RevealEntrance(*this);
            }
        }
        story::AdvanceStory(*this);
        return;
    case 781:
        if (++entrance_tint > 255) {
            entrance_tint = 255;
        }
        switch (sequence) {
        case 0:
            if (sequence_time % 15 == 0) {
                float cloud[3];
                cloud[0] = 0;
                cloud[1] = 0;
                cloud[2] = RandomRange(2) + 1.0f;
                Spawn(995, static_cast<float>(RandomRange(640)), -200,
                      1 - 2 * (RandomRange(100) < 50), 1, cloud, 3);
            }
            break;
        case 1:
            unknown_86c[0] = 1;
            OverrideCameraX(true, 640);
            OverrideCameraY(true, 0);
            OverrideCameraScale(true, 1);
            if (!action_data[1]) {
                const float velocity = action_values[0];
                action_values[1] += velocity;
                action_values[0] -= 0.5f;
                background_y = action_values[1];
                if (action_values[1] <= 0) {
                    action_values[1] = 0;
                    action_data[1] = 1;
                    background_y = 0;
                }
            }
            SetBackgroundOffset(0, background_y);
            if (action_data[1] == 1) {
                SetAction(kStoryIdle);
                return;
            }
            break;
        }
        break;
    case 795:
        if (story::LandedDuringEntrance(*this)) {
            SetSequence(1);
            position.y = GroundHeight();
            Stop();
            return;
        }
        story::AdvanceStory(*this);
        return;
    case action_start::kStoryEntrance:
        Descend(*this, kLand, 480);
        return;
    case action_start::kStoryAppearance:
        Descend(*this, 709, 800);
        return;
    default:
        UpdateCommonAction();
        return;
    }
    Advance();
}
