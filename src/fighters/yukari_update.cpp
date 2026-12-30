#include "fighters/yukari.h"

#include "battle/environment.h"
#include "battle/hit_update.h"
#include "core/math.h"
#include "fighters/action_start.h"
#include "fighters/action_update.h"
#include "fighters/flight_update.h"
#include "fighters/spell_update.h"
#include "fighters/story_update.h"
// Keep regular inline <math.h> helpers out-of-line inside __forceinline action helpers.
#pragma inline_depth(0)
#include "fighters/yukari_portals.h"
#include "fighters/yukari_shots.h"
#include "fighters/yukari_skills.h"
#include "fighters/yukari_spells.h"
#include "fighters/yukari_story.h"

namespace {

using namespace action_update;
using namespace hit_update;

__forceinline void GuardPair(Yukari& fighter, float* angle, int x, int y) {
    angle[0] = 10;
    fighter.Spawn(998, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                  fighter.direction, 1, angle, 1);
    angle[0] = -10;
    fighter.Spawn(998, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                  fighter.direction, 1, angle, 1);
}

__forceinline void GuardEffect(Yukari& fighter) {
    if (fighter.action > Character::kLastHit && fighter.action < 159 &&
        !fighter.guard_effect_active) {
        fighter.guard_effect_active = 1;
        float angle[1];
        if (fighter.action > Character::kLastHit && fighter.action < 154) {
            GuardPair(fighter, angle, 80, 130);
        }
        if (fighter.action > 153 && fighter.action < 158) {
            GuardPair(fighter, angle, 60, 80);
        }
        if (fighter.action == Character::kAirGuardAction) {
            GuardPair(fighter, angle, 75, 140);
        }
    }
}

__forceinline void HitEffect(Yukari& fighter) {
    if (!fighter.hit_effect_active) {
        fighter.hit_effect_active = 1;
        fighter.Spawn(999, fighter.position.x, fighter.position.y, fighter.direction, -1, 0, 0);
    }
}

__forceinline void BeginWakeup(Yukari& fighter) {
    float gap[3];
    gap[0] = 0;
    gap[1] = 0;
    gap[2] = 0;
    fighter.Spawn(981, fighter.position.x, fighter.position.y, fighter.direction, -1, gap, 3);
    gap[2] = 6;
    fighter.Spawn(981, fighter.position.x, fighter.position.y, fighter.direction, -1, gap, 3);
}

__forceinline void EndWakeup(Yukari& fighter) {
    float gap[3];
    gap[0] = 0;
    gap[1] = 0;
    gap[2] = 3;
    fighter.Spawn(981, fighter.position.x, fighter.position.y, fighter.direction, -1, gap, 3);
}

__forceinline void WakeupSlide(Yukari& fighter, float impulse) {
    if (EnteredFrame(fighter, 0)) {
        BeginWakeup(fighter);
    }
    if (fighter.frame == 0 || fighter.frame >= 22) {
        fighter.CheckLedge();
    }
    if (FinishWakeup(fighter)) {
        return;
    }
    if (EnteredFrame(fighter, 9)) {
        fighter.speed.x = impulse;
    }
    if (EnteredFrame(fighter, 10)) {
        fighter.speed.x = 0;
        EndWakeup(fighter);
    }
    if (EnteredFrame(fighter, 23)) {
        FaceAfterWakeup(fighter);
    }
}

enum DashKind { kNormalDash, kGuardEscape };
enum DashDirection { kForwards, kBackwards };

__forceinline void ForwardDash(Yukari& fighter, DashKind kind) {
    fighter.CheckLedge();
    fighter.preserve_speed = true;
    if (kind == kNormalDash && fighter.speed.x > 8) {
        fighter.speed.x -= 0.5f;
        if (fighter.speed.x < 8) {
            fighter.speed.x = 8;
        }
    }
    fighter.Advance();
    if (fighter.sequence == 0 && EnteredFrame(fighter, 3)) {
        fighter.SetHorizontalSpeed(kind == kGuardEscape ? 5.5f : 11.0f);
        DashBurst(fighter, 80, 80);
    }
    if (fighter.sequence == 1) {
        DashDust(fighter, false);
        if (kind == kNormalDash && fighter.input.vertical < 0) {
            if (fighter.input.horizontal * fighter.direction > 0) {
                fighter.SetAction(212);
            } else {
                fighter.SetAction(211);
            }
            return;
        }
        ++fighter.action_data[0];
        if ((fighter.direction * fighter.input.horizontal <= 0 &&
             fighter.action_data[0] > (kind == kGuardEscape ? 13 : 5)) ||
            fighter.action_data[0] > 60) {
            fighter.SetAction(Character::kDashStop);
        }
    }
}

__forceinline void BackDash(Yukari& fighter, DashKind kind) {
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
    if (kind == kNormalDash && fighter.sequence == 5 && fighter.sequence_time >= 10) {
        if (fighter.direction == 1) {
            fighter.position.x = 1240;
            fighter.position.y = fighter.GroundHeight();
        } else {
            fighter.position.x = 40;
            fighter.position.y = fighter.GroundHeight();
        }
        if (fighter.sequence_time == 70) {
            float gap[3];
            gap[0] = 0;
            gap[1] = 0;
            gap[2] = 1;
            fighter.Spawn(849, fighter.position.x + 200 * fighter.direction,
                          fighter.position.y + 70, -fighter.direction, -1, gap, 3);
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        fighter.speed.x = 0;
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetHorizontalSpeed(-10);
        fighter.speed.y = 5;
        fighter.gravity.y = 0.6f;
        BackDashBurst(fighter, 80);
    }
    if (kind == kNormalDash) {
        if (EnteredSequence(fighter, 4)) {
            fighter.SetAction(Character::kIdle);
            fighter.speed.x = 0;
            return;
        }
        if (EnteredSequence(fighter, 5)) {
            if (fighter.direction == 1) {
                fighter.PlayCharacterSound(4);
            } else {
                fighter.PlayCharacterSound(5);
            }
            float gap[3];
            gap[0] = 0;
            gap[1] = 0;
            gap[2] = 0;
            fighter.Spawn(849, fighter.position.x, fighter.position.y, fighter.direction, -1, gap,
                          3);
        }
    }
}

__forceinline bool DustFrame(const Yukari& fighter, DashDirection travel, DashKind kind) {
    if (travel == kForwards) {
        return fighter.sequence == 1 || fighter.sequence == 2;
    }
    return kind == kGuardEscape ? fighter.frame <= 7 : fighter.sequence < 3;
}

__forceinline int ImpulseFrame(DashDirection travel, DashKind kind) {
    if (travel == kForwards) {
        return 3;
    }
    return kind == kGuardEscape ? 2 : 1;
}

__forceinline void AirDash(Yukari& fighter, DashDirection travel, DashKind kind) {
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding()) {
        if (kind == kGuardEscape && travel == kBackwards) {
            Land(fighter);
        } else {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetAction(Character::kLand);
        }
        return;
    }
    if (DustFrame(fighter, travel, kind)) {
        DashDust(fighter, travel == kBackwards);
    }
    if (fighter.Advance() && kind == kGuardEscape) {
        fighter.SetAction(Character::kFalling);
    }
    if (fighter.sequence == 0 && EnteredFrame(fighter, ImpulseFrame(travel, kind))) {
        fighter.SetHorizontalSpeed(travel == kBackwards ? -9 : 9);
        fighter.speed.y = 5;
        fighter.gravity.y = 0.45f;
        if (travel == kBackwards) {
            BackDashBurst(fighter, 120);
        } else {
            DashBurst(fighter, 80, 110);
        }
    }
    if (travel == kForwards && fighter.sequence == 2 && EnteredFrame(fighter, 3)) {
        fighter.TurnKeepingSpeed();
    }
    if (travel == kBackwards && kind == kNormalDash &&
        fighter.sequence == 0 && EnteredFrame(fighter, 9)) {
        fighter.TurnKeepingSpeed();
    }
}

__forceinline void AccelerateFlight(Yukari& fighter) {
    fighter.action_values[0] += 0.3f;
    if (fighter.action_values[0] > 10) {
        fighter.action_values[0] = 10;
    }
}

__forceinline void StrikeEffect(Yukari& fighter, float pose, char layer = 1) {
    float effect[3];
    effect[0] = 0;
    effect[1] = 0;
    effect[2] = pose;
    fighter.Spawn(848, fighter.position.x, fighter.position.y, fighter.direction, layer, effect, 3);
}

__forceinline void ChargeStrike(Yukari& fighter, bool crouch) {
    if (InterruptGroundAttack(fighter, true)) {
        return;
    }
    if (fighter.preserve_speed) {
        BrakeSlide(fighter, 0.5f);
    }
    if (!fighter.input.buttons[0]) {
        fighter.charging = 0;
    }
    if (fighter.Advance()) {
        fighter.SetAction(crouch ? Character::kCrouching : Character::kIdle);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(crouch ? Character::kCrouching : Character::kIdle);
        return;
    }
    if (fighter.sequence == 0) {
        if (crouch) {
            if (EnteredFrame(fighter, 1)) {
                StrikeEffect(fighter, 6, -1);
            }
        } else if (EnteredFrame(fighter, 2)) {
            if (fighter.charging) {
                fighter.NextSequence();
                fighter.CreateEffect(62, fighter.position.x - 92 * fighter.direction,
                                     fighter.position.y + 224, fighter.direction, 1);
                return;
            }
            fighter.speed.x = 10;
            fighter.preserve_speed = false;
        }
        if (EnteredFrame(fighter, 4)) {
            fighter.PlayCommonSound(29);
            fighter.speed.x = 0;
        }
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 1)) {
            fighter.speed.x = 20;
            fighter.preserve_speed = false;
        }
        if (EnteredFrame(fighter, 3)) {
            if (crouch) {
                fighter.PlayCharacterSound(0);
            } else {
                fighter.PlayCommonSound(29);
            }
            fighter.speed.x = 0;
        }
    }
}

__forceinline void DivingStrike(Yukari& fighter) {
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding()) {
        fighter.SetAction(Character::kLand);
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return;
    }
    if (fighter.action_data[0] == 1) {
        fighter.speed.x *= 0.9f;
        if (fighter.speed.x < 2) {
            fighter.speed.x = 2;
        }
    }
    AdvanceOrFall(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 2)) {
            StrikeEffect(fighter, 3);
        }
        if (EnteredFrame(fighter, 4)) {
            fighter.speed.x = 15;
            fighter.speed.y = 0;
            fighter.gravity.y = 0;
            fighter.PlayCharacterSound(0);
            fighter.action_data[0] = 1;
        }
        if (EnteredFrame(fighter, 10)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

} // namespace

void Yukari::Update() {
    using namespace action_update;
    using namespace hit_update;
    using namespace yukari_update;

    center_x = 0;
    center_y = 100;
    if (hp <= 0) {
        skill_111_count = 0;
    }
    if (opponent->hp <= 0) {
        skill_111_count = 0;
    }
    if (IsHit()) {
        clamp_vertical = true;
        clamp_horizontal = true;
    }
    GuardEffect(*this);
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
        Jump(*this, 0, 12.5f, 0.55f);
        return;
    case kJumpForward:
        Jump(*this, 4, 12.5f, 0.55f);
        return;
    case kJumpBack:
        Jump(*this, -4, 12.5f, 0.55f);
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
        if (EnteredSequence(*this, 1)) {
            HitEffect(*this);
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
        if (BounceOffWall(*this)) {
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
            KnockDown(*this, true, 2);
            return;
        }
        if (BounceOffWall(*this)) {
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
            PlayCommonSound(22);
            SaveImpact(*this);
            position.y = GroundHeight();
            SetAction(97);
            rotation.z = 0;
            ShakeCamera(4);
            Reset();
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
                FinishBounce(*this, 89, true);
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
            position.y = GroundHeight();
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

    // Wakeup
    case kFirstWakeup:
        WakeupSlide(*this, 30);
        return;
    case 198:
        WakeupSlide(*this, -30);
        return;
    case kLastWakeup:
        if (frame == 0 || frame >= 22) {
            CheckLedge();
        }
        if (EnteredFrame(*this, 0)) {
            BeginWakeup(*this);
        }
        if (FinishWakeup(*this)) {
            return;
        }
        if (EnteredFrame(*this, 10) && cards > 0) {
            if (control_mode == kStoryOpponent && hand[0].id >= 16 && hand[0].id <= 19) {
                channels.alpha = 0;
                position.x = 640;
                position.y = 200;
                SetAction(750);
                direction = 1;
                return;
            }
            EndWakeup(*this);
        }
        if (EnteredFrame(*this, 23)) {
            FaceAfterWakeup(*this);
        }
        return;

    // Movement
    case kDashForward:
        ForwardDash(*this, kNormalDash);
        return;
    case kDashBack:
        BackDash(*this, kNormalDash);
        return;
    case kAirDashForward:
        AirDash(*this, kForwards, kNormalDash);
        return;
    case kAirDashBack:
        AirDash(*this, kBackwards, kNormalDash);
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
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        HighJump(*this, 0, 20, 0.65f);
        return;
    case kJumpCancelForward:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        HighJump(*this, 9, 15, 0.65f);
        return;
    case kJumpCancelBack:
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        HighJump(*this, -9, 15, 0.65f);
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
        HighJump(*this, 1, 18.5f, 0.65f);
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
        HighJump(*this, 10, 15, 0.65f);
        return;
    // Only aimed flight also clears gravity when landing. The separate
    // slide exits let VC8 share the remainder of the landing sequence.
    case kFlight:
        if (Advance()) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            PlayCommonSound(31);
        }
        if (!sequence_time && !frame_time && !frame && sequence == 6) {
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
    case action_start::kAlternateFlight: // Flight aimed at the opponent
        if (Advance()) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            PlayCommonSound(31);
        }
        if (!sequence_time && !frame_time && !frame && sequence == 6) {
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
            flight_update::Steer(*this, 1, 2);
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
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        HighJump(*this, 0, 20, 0.65f);
        return;
    // These escapes have the same launch speeds as the side jumps.
    // Keep both entries here so VC8 can fold the complete actions.
    case 221:
        HighJumpOrLand(*this, 9, 15, 0.65f);
        return;
    case kEscapeDownBack:
        HighJumpOrLand(*this, -9, 15, 0.65f);
        return;
    case kEscapeForward:
        ForwardDash(*this, kGuardEscape);
        return;
    case kEscapeBack:
        BackDash(*this, kGuardEscape);
        return;
    case kEscapeAirBack:
        AirDash(*this, kBackwards, kGuardEscape);
        return;
    case kEscapeAirForward:
        AirDash(*this, kForwards, kGuardEscape);
        return;

    // Strikes
    case 300:
    case 320:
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
        if (frame >= 5) {
            BrakeForward(*this, 0.2f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            speed.x = 2;
            preserve_speed = false;
            StrikeEffect(*this, 0);
        }
        if (EnteredFrame(*this, 4)) {
            PlayCharacterSound(0);
            preserve_speed = false;
        }
        return;
    case 302:
        ChargeStrike(*this, false);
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
        ChargeStrike(*this, true);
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
        if (EnteredFrame(*this, 2)) {
            StrikeEffect(*this, 2);
        }
        if (EnteredFrame(*this, 3)) {
            PlayCharacterSound(0);
        }
        return;
    case 306:
        speed.y -= gravity.y;
        if (IsLanding()) {
            SetAction(kLand);
            position.y = GroundHeight();
            Stop();
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredFrame(*this, 2)) {
            StrikeEffect(*this, 1);
        }
        if (EnteredFrame(*this, 5)) {
            PlayCharacterSound(0);
        }
        return;
    case 307:
        DivingStrike(*this);
        return;
    case 308:
        if (sequence == 1) {
            center.x = 0;
            center.y = 135;
            rotation.z += 35;
            if (IsLanding()) {
                rotation.z = 0;
                Stop();
                position.y = GroundHeight();
                NextSequence();
                return;
            }
            if (sequence_time % 20 == 0) {
                PlayCommonSound(29);
            }
        }
        if (sequence == 2) {
            CheckLedge();
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            speed.x = 7.5f;
            speed.y = -7.5f;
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
        if (EnteredFrame(*this, 2)) {
            StrikeEffect(*this, 2);
        }
        if (EnteredFrame(*this, 3)) {
            PlayCharacterSound(0);
        }
        return;
    case 310:
        RenewContact(*this);
        if (sequence == 1) {
            speed.y -= gravity.y * 0.5f;
            rotation.z += 40;
            speed.y -= gravity.y;
            if (sequence_time % 15 == 0) {
                PlayCommonSound(27);
            }
            if (position.y + speed.y <= GroundHeight() && speed.y < 0) {
                speed.y = 0;
                position.y = GroundHeight();
                NextSequence();
                rotation.z = 0;
                Reset();
                return;
            }
        }
        if (sequence == 2) {
            BrakeForward(*this, 1);
        }
        AdvanceOrIdle(*this);
        return;
    case 321:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (frame > 1) {
            BrakeForward(*this, 2);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            speed.x = 5;
            preserve_speed = false;
            StrikeEffect(*this, 5);
        }
        if (EnteredFrame(*this, 4)) {
            PlayCharacterSound(0);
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
        if (EnteredFrame(*this, 2)) {
            speed.x = 10;
            preserve_speed = false;
        }
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(29);
        }
        if (EnteredFrame(*this, 4)) {
            speed.x = 0;
        }
        return;

    // Light projectiles
    case 400:
        FanShot(*this, kGroundShot, kNearFan);
        return;
    case 401:
        FanShot(*this, kGroundShot, kFarFan);
        return;
    case 402:
        CheckLedge();
        if (!input.buttons[1]) {
            charging = 0;
        }
        if (EnteredSequence(*this, 0)) {
            OpenFan(*this, 0);
        }
        LowFan(*this, kGroundShot);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 0 && EnteredFrame(*this, 5)) {
            action_data[0] = 1;
            SpendSpirit(200, 45);
            action_values[2] = -60;
        }
        if (sequence == 1 && EnteredFrame(*this, 2)) {
            action_data[0] = 1;
            SpendSpirit(200, 45);
            AimFan(*this, 10, false);
        }
        return;
    case 404:
        FanShot(*this, kAirShot, kNearFan);
        return;
    case 405:
        FanShot(*this, kAirShot, kFarFan);
        return;
    case 406:
        LowAirShot(*this);
        return;
    case 408:
        if (frame >= 10) {
            speed.x -= 1;
            CheckLedge();
        } else {
            speed.x -= 0.1f;
        }
        if (speed.x < 0) {
            speed.x = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 2)) {
            StrikeEffect(*this, 1);
        }
        if (EnteredFrame(*this, 5)) {
            PlayCommonSound(29);
        }
        return;

    // Heavy projectiles
    case 410:
        HeavyShot(*this, kGroundShot, kHorizontal, 90);
        return;
    case 411:
        HeavyShot(*this, kGroundShot, kVertical, 90);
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
        if (sequence == 0 && frame == 3 && frame_time == 0) {
            SpendSpirit(200, 60);
            collision = kHitContact;
            GainCardGauge(50);
            PlayCharacterSound(3);
            float shot[4];
            for (float i = 0; i < 5; ++i) {
                shot[0] = 0;
                shot[1] = 10;
                shot[2] = 0;
                shot[3] = i * 5 + 10;
                Spawn(801, position.x + 75 * direction, position.y + 50, direction, 1, shot, 4);
            }
        }
        if (sequence == 1 && sequence_time > 20) {
            NextSequence();
        }
        return;
    case 414:
        HeavyShot(*this, kAirShot, kHorizontal, 90);
        return;
    case 415:
        HeavyShot(*this, kAirShot, kVertical, 90);
        return;
    case 416:
        HeavyShot(*this, kAirShot, kHorizontal, 120);
        return;
    case 418:
        CheckLedge();
        preserve_speed = false;
        BrakeForward(*this, 0.5f);
        if (!input.buttons[0]) {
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
            if (EnteredFrame(*this, 1)) {
                StrikeEffect(*this, 6, -1);
            }
            if (EnteredFrame(*this, 3)) {
                PlayCommonSound(29);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                speed.x = 20;
                preserve_speed = false;
            }
            if (EnteredFrame(*this, 3)) {
                PlayCharacterSound(0);
                speed.x = 0;
            }
        }
        return;

    // Gap skills
    case 500:
        FallingGap(*this, kGroundShot, kSkillB);
        return;
    case 501:
        FallingGap(*this, kGroundShot, kSkillC);
        return;
    case 502:
        FallingGap(*this, kAirShot, kSkillB);
        return;
    case 503:
        FallingGap(*this, kAirShot, kSkillC);
        return;
    case 505:
        ForwardGap(*this, kSkillB);
        return;
    case 506:
        ForwardGap(*this, kSkillC);
        return;
    case 510:
        GateShot(*this, kGroundShot, kSkillB);
        return;
    case 511:
        GateShot(*this, kGroundShot, kSkillC);
        return;
    case 512:
        GateShot(*this, kAirShot, kSkillB);
        return;
    case 513:
        GateShot(*this, kAirShot, kSkillC);
        return;

    // Spinning attacks
    case 520:
        RisingSpin(*this);
        return;
    case 521:
        ForwardSpin(*this);
        return;
    case 522:
        AirSpin(*this, kSkillB);
        return;
    case 523:
        AirSpin(*this, kSkillC);
        return;
    case 525:
        HeldSpin(*this, kGroundShot, kSkillB, 0);
        return;
    case 526:
        HeldSpin(*this, kGroundShot, kSkillC, -30);
        return;
    case 527:
        HeldSpin(*this, kAirShot, kSkillB, 45);
        return;
    case 528:
        HeldSpin(*this, kAirShot, kSkillC, 30);
        return;
    case 530:
        StageEdge(*this, false);
        return;
    case 531:
        StageEdge(*this, true);
        return;

    // Barriers and traps
    case 540:
        DeployBarrier(*this, kGroundShot, kSkillB, kNormalBarrier);
        return;
    case 541:
        DeployBarrier(*this, kGroundShot, kSkillC, kNormalBarrier);
        return;
    case 542:
        DeployBarrier(*this, kAirShot, kSkillB, kNormalBarrier);
        return;
    case 543:
        DeployBarrier(*this, kAirShot, kSkillC, kNormalBarrier);
        return;
    case 545:
        TrapSkill(*this, kGroundShot, kSkillB);
        return;
    case 546:
        TrapSkill(*this, kGroundShot, kSkillC);
        return;
    case 547:
        TrapSkill(*this, kAirShot, kSkillB);
        return;
    case 548:
        TrapSkill(*this, kAirShot, kSkillC);
        return;
    case 550:
        DeployBarrier(*this, kGroundShot, kSkillB, kSparkBarrier);
        return;
    case 551:
        DeployBarrier(*this, kGroundShot, kSkillC, kSparkBarrier);
        return;
    case 552:
        DeployBarrier(*this, kAirShot, kSkillB, kSparkBarrier);
        return;
    case 553:
        DeployBarrier(*this, kAirShot, kSkillC, kSparkBarrier);
        return;

    // Movement through gaps
    case 560:
        GapRush(*this);
        return;
    case 561:
        GapDive(*this);
        return;
    case 562:
        GapRush(*this);
        return;
    case 563:
        GapDive(*this);
        return;
    case 565:
        PortalSkill(*this, kSkillB);
        return;
    case 566:
        PortalSkill(*this, kSkillC);
        return;
    case 570:
        CheckLedge();
        skill_index = 11;
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 7)) {
            SaveLocation(*this);
        }
        return;
    case 571:
        ReturnToLocation(*this);
        return;
    case 572:
        SaveAirLocation(*this);
        return;
    case 573:
        ReturnToLocation(*this);
        return;

    // Spell cards
    case 600:
        GroundSpell(*this, 850, 1, 4, -55, 122, 150, 145, 50);
        return;
    case 601:
        GroundSpell(*this, 851, 3, 4, 0, 100, 75, 135, 51);
        return;
    case 602:
        BeginSpell(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 2)) {
                CastSpell(*this, 34, 152);
            }
            if (EnteredFrame(*this, 4) && direction * input.horizontal < 0) {
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 6)) {
                FloorSpell(*this, false);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 2)) {
            FloorSpell(*this, true);
        }
        return;
    case 603:
        GroundSpell(*this, 853, 2, 5, -55, 122, 150, 145, 50);
        return;
    case 604:
        GroundSpell(*this, 854, 3, 4, 0, 100, 75, 135, 51);
        return;
    case 605:
        BeginSpell(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 0) {
            if (EnteredFrame(*this, 2)) {
                CastSpell(*this, 34, 152);
            }
            if (EnteredFrame(*this, 6)) {
                float shot[3];
                shot[0] = 0;
                shot[1] = 20;
                shot[2] = 0;
                CrossArm(*this, shot);
                shot[0] = 90;
                CrossArm(*this, shot);
                shot[0] = -90;
                CrossArm(*this, shot);
                shot[0] = 180;
                CrossArm(*this, shot);
                PlayCharacterSound(56);
            }
        }
        return;
    case 606:
        SpellShower(*this, kGroundShot, kLocalShower);
        return;
    case 656:
        SpellShower(*this, kAirShot, kLocalShower);
        return;
    case 607:
        TargetSpell(*this, kGroundShot);
        return;
    case 657:
        TargetSpell(*this, kAirShot);
        return;
    case 608:
        SpellShower(*this, kGroundShot, kFullScreen);
        return;
    case 658:
        SpellShower(*this, kAirShot, kFullScreen);
        return;
    case 615:
        BeginSpell(*this);
        if (sequence == 0) {
            if (EnteredFrame(*this, 3)) {
                CastSpell(*this, -43, 150);
            }
            if (EnteredFrame(*this, 6)) {
                float shot[3];
                shot[0] = 0;
                shot[1] = 0;
                shot[2] = 0;
                Spawn(865, position.x - 150 * direction, 200, direction, -2, shot, 3);
                PlayCharacterSound(53);
            }
        }
        return;
    case 695:
        SystemCard(*this, 4);
        return;
    case 696:
        CheckLedge();
        if (frame > 1) {
            BrakeForward(*this, 2);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            speed.x = 5;
            preserve_speed = false;
        }
        if (EnteredFrame(*this, 4)) {
            PlayCharacterSound(0);
            preserve_speed = false;
        }
        return;

    // Story patterns and entrances
    case 710:
        StoryRings(*this);
        return;
    case 720:
        StoryPortalAttack(*this, kTrackOpponent);
        return;
    case 721:
        StoryPortalAttack(*this, kRandomHeight);
        return;
    case 730:
        StoryScatter(*this);
        return;
    case 740:
        CheckLedge();
        story::AdvanceStory(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        StoryTarget(*this);
        return;
    case 741:
        CheckLedge();
        story::AdvanceStory(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (sequence == 0 && EnteredFrame(*this, 6)) {
            switch (g_Difficulty) {
            case 3:
                edge_timer = 150;
                break;
            case 2:
                edge_timer = 115;
                break;
            case 1:
                edge_timer = 80;
                break;
            case 0:
                edge_timer = 45;
                break;
            }
            edge_step = 0;
        }
        return;
    case 750:
        StoryEntrance(*this);
        return;
    case 770:
        story::ShowCard(*this, 4);
        return;
    case 771:
        if (channels.alpha >= 5) {
            channels.alpha -= 5;
            story::AdvanceStory(*this);
            return;
        }
        channels.alpha = 0;
        position.x = 640;
        position.y = 200;
        direction = 1;
        SetAction(750);
        return;
    case 794:
        story::AdvanceStory(*this);
        if (sequence == 0) {
            StoryPortal(*this, 899, 4);
        }
        return;
    case 795:
        story::Fall(*this, false);
        return;
    case action_start::kStoryEntrance:
        speed.x = 2.5f;
        if (sequence == 1 && position.x >= 480) {
            position.x = 480;
            Stop();
            SetAction(kIdle);
            return;
        }
        AdvanceOrIdle(*this);
        return;
    case action_start::kStoryAppearance:
        speed.x = 2.5f;
        if (sequence == 1 && position.x <= 800) {
            position.x = 800;
            Stop();
            SetAction(kStoryIdle);
            return;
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
