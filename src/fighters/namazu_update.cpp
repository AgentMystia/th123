#include "fighters/namazu.h"

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/butterfly_attacks.h"
#include "fighters/butterfly_motion.h"
#include "fighters/flight_recovery.h"
#include "fighters/namazu_dive.h"
#include "fighters/namazu_final.h"
#include "fighters/namazu_skills.h"
#include "fighters/namazu_spells.h"
#include "fighters/namazu_story.h"
#include "fighters/spell_update.h"
#include "fighters/story_defense.h"
#include "fighters/story_motion.h"
#include "fighters/story_update.h"

namespace {

using namespace action_update;
using namespace butterfly_update;

__forceinline void StoryDefense(Namazu& fighter) {
    fighter.guard_lock = 2;
    fighter.defense_scale = 0.25f;
    fighter.damage_accumulation_scale = 2;
    fighter.stagger_scale = 0;
    fighter.story_armor_icon = 0;
    if (fighter.cards >= 1) {
        switch (fighter.hand[0].id) {
        case 0: case 1: case 2: case 3:
            story::ApplyArmor(fighter, 0.1f, 5, 7.5f, 15);
            break;
        case 4: case 5: case 6: case 7:
            story::ApplyArmor(fighter, 0.1f, 5, 10, 20);
            break;
        case 8: case 9: case 10: case 11:
            story::ApplyArmor(fighter, 0.1f, 3, 5, 10);
            break;
        case 12: case 13: case 14: case 15:
            story::ApplyArmor(fighter, 0.1f, 2.5f, 5, 10);
            break;
        case 16: case 17: case 18: case 19:
            // The last card changes incoming damage on exposed frames.
            fighter.guard_lock = 2;
            fighter.defense_scale = 0.1f;
            fighter.damage_accumulation_scale = 2.5f;
            fighter.stagger_scale = 0;
            fighter.story_armor_icon = 1;
            if (fighter.attack_frame->unknown_a0[2] == 1) {
                fighter.story_armor_icon = 3;
                fighter.defense_scale = 0.2f;
            }
            if (fighter.attack_frame->unknown_a0[2] == 2) {
                fighter.story_armor_icon = 3;
                fighter.defense_scale = 0.3f;
            }
            break;
        }
    }
    if (fighter.story_armor_state == 1) {
        if (fighter.accumulated_damage >= fighter.max_hp && !fighter.knocked_out) {
            story::StartBreak(fighter);
            if (fighter.cards >= 1) {
                switch (fighter.hand[0].id) {
                case 0: case 1: case 2: case 3:
                    fighter.break_time = 300;
                    fighter.break_duration = 300;
                    break;
                case 4: case 5: case 6: case 7:
                    fighter.break_time = 300;
                    fighter.break_duration = 300;
                    break;
                case 8: case 9: case 10: case 11:
                    fighter.break_time = 300;
                    fighter.break_duration = 300;
                    break;
                case 12: case 13: case 14: case 15:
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

__forceinline bool LandingFromJump(Namazu& fighter) {
    if (!fighter.sequence) {
        fighter.CheckLedge();
    }
    return fighter.IsLanding();
}

__forceinline void FinishAirShot(Namazu& fighter) {
    fighter.gravity.y = 0;
    fighter.air_moves = 0;
    fighter.position.y = fighter.GroundHeight();
    fighter.Stop();
}

__forceinline void HitMotion(Namazu& fighter, float gravity) {
    fighter.speed.y -= gravity;
    fighter.speed.x += 0.1f;
    if (fighter.speed.x > -1) {
        fighter.speed.x = -1;
    }
    if (!fighter.shadow) {
        fighter.shadow = true;
    }
}

// The charged arc is wider in the air. Action 416 reverses both arcs.
__forceinline void EmitArc(Namazu& fighter, int interval, int last, bool reverse) {
    if (!(fighter.action_data[1] % interval) && fighter.action_data[2] <= last) {
        fighter.PlayCharacterSound(2);
        fighter.collision = AttackObject::kHitContact;
        fighter.GainCardGauge(10);
        float args[3];
        if (reverse) {
            args[0] = static_cast<float>(interval == 5 ?
                (fighter.action_data[2] + 12) * 10 : (-30 - fighter.action_data[2]) * 7);
        } else {
            args[0] = static_cast<float>(interval == 5 ?
                -135 - fighter.action_data[2] * 10 : -120 - fighter.action_data[2] * 7);
        }
        args[1] = 8;
        args[2] = 1;
        fighter.Spawn(801, fighter.position.x + fighter.direction * 57,
                      fighter.position.y + 200, fighter.direction, 1, args, 3);
        args[0] = 0;
        args[1] = 0;
        args[2] = 0;
        fighter.Spawn(801, fighter.position.x + fighter.direction * 57,
                      fighter.position.y + 200, fighter.direction, 1, args, 3);
        ++fighter.action_data[2];
    }
    ++fighter.action_data[1];
}

} // namespace

void Namazu::Update() {
    using namespace action_update;
    using namespace butterfly_update;
    using namespace namazu_update;

    center_x = 0;
    center_y = 90;
    if (IsHit()) {
        ClearMask();
    }
    if (control_mode == kStoryOpponent) {
        StoryDefense(*this);
    }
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
        SetHorizontalSpeed(4);
        break;
    case kWalkBack:
        CheckLedge();
        SetHorizontalSpeed(-4);
        break;
    case kJump:
        if (!sequence) {
            CheckLedge();
        }
        if (!sequence && !preserve_speed) {
            Stop();
        }
        if (sequence > 0) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Land(*this);
                return;
            }
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            speed.x = story_jump_speed.x;
            speed.y = story_jump_speed.y;
            gravity.y = story_jump_gravity;
        }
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
            Land(*this);
            return;
        }
        break;
    case kLand:
        CheckLedge();
        Stop();
        AdvanceOrIdle(*this);
        return;

    case kFirstHit: case 51: case 52: case 53: case 54: case 55:
    case 56: case 57: case 58: case 59: case 60: case 61:
    case 62: case 63: case 64: case 65: case 66: case 67:
        HitMotion(*this, 0.35f);
        if (IsLanding()) {
            PlayCharacterSound(0);
            Stop();
            position.y = GroundHeight();
            ShakeCamera(2);
            ImpactDust(*this);
            SetAction(kLand);
            return;
        }
        AdvanceOrIdle(*this);
        return;
    case 70: case 71: case 72: case 73: case 74:
    case 75: case 76: case 77: case 78: case 79:
    case 80: case 81: case 82: case 83: case 84:
    case 85: case 86: case 87: case 88:
        HitMotion(*this, 0.3f);
        if (IsLanding()) {
            position.y = GroundHeight();
            PlayCharacterSound(0);
            action_values[0] = speed.x;
            action_values[1] = speed.y;
            Stop();
            ShakeCamera(10);
            ImpactDust(*this);
            SetAction(96);
            return;
        }
        if (Advance()) {
            SetAction(kLastWakeup);
        }
        return;
    case 96:
        if (sequence == 1) {
            speed.y -= 0.2f;
            speed.x += 0.1f;
            if (speed.x > 0) {
                speed.x = 0;
            }
            if (IsLanding()) {
                position.y = GroundHeight();
                PlayCharacterSound(0);
                Stop();
                ShakeCamera(2);
                SetAction(kLastDown);
                NextSequence();
                return;
            }
        } else {
            CheckLedge();
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            speed.x = action_values[0] * 0.2f;
            speed.y = -action_values[1] * 0.2f;
            gravity.y = 0.2f;
        }
        return;
    case kLastDown:
        CheckLedge();
        if (sequence == 3) {
            shadow = false;
            if (channels.alpha > 3) {
                channels.alpha -= 3;
            } else {
                channels.alpha = 0;
            }
        }
        if (hp <= 0) {
            strike_immunity = 3;
            projectile_immunity = 3;
        }
        Advance();
        if (EnteredSequence(*this, 2)) {
            if (!hold_down && !skip_wakeup) {
                if (cards > 0 && control_mode == kStoryOpponent && hand[0].id >= 248) {
                    RestoreHealth();
                    flag_868 = false;
                }
                strike_immunity = 3;
                projectile_immunity = 3;
                SetAction(kLastWakeup);
                knocked_out = 0;
                round_ready = true;
            }
            skip_wakeup = false;
        }
        return;
    case kLastHit:
        if (speed.y > 0) {
            speed.y -= gravity.y;
        } else {
            speed.y -= gravity.y * 0.25f;
        }
        if (IsLanding()) {
            PlayCharacterSound(0);
            action_values[0] = speed.x;
            action_values[1] = speed.y;
            position.y = GroundHeight();
            Stop();
            ShakeCamera(10);
            ImpactDust(*this);
            SetAction(96);
            rotation.z = 0;
            ShakeCamera(2);
            Reset();
            return;
        }
        Advance();
        return;
    case kLastWakeup:
        CheckLedge();
        if (hp <= 0) {
            strike_immunity = 3;
            projectile_immunity = 3;
        }
        if (Advance()) {
            strike_immunity = 3;
            projectile_immunity = 3;
            SetAction(kIdle);
            FaceAfterWakeup(*this);
        }
        return;

    case kDashForward:
        ForwardDash(*this, false);
        return;
    case kDashBack: {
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
    // Keep each landing return in its own switch branch. VC8 shares the
    // jump and landing tails differently when the whole case is inlined.
    case kJumpCancel:
        if (LandingFromJump(*this)) {
            Land(*this);
            return;
        }
        HighJump(*this, 0, 18.5f, 0.55f);
        return;
    case kJumpCancelForward:
        if (LandingFromJump(*this)) {
            Land(*this);
            return;
        }
        HighJump(*this, 10, 13.5f, 0.5f);
        return;
    case kJumpCancelBack:
        if (LandingFromJump(*this)) {
            Land(*this);
            return;
        }
        HighJump(*this, -10, 13.5f, 0.5f);
        return;
    case 211:
        if (LandingFromJump(*this)) {
            Land(*this);
            return;
        }
        HighJump(*this, 2, 18.5f, 0.55f);
        return;
    case 212:
        if (LandingFromJump(*this)) {
            Land(*this);
            return;
        }
        HighJump(*this, 10, 13.5f, 0.5f);
        return;
    // Regular flight follows the controls. Action 217 tracks a point above the rival.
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
        }
        if (sequence > 0 && sequence < 9) {
            flight_update::Steer(*this, 5, 6, true);
            if (weather == kFreeGuardEscape) {
                SpendSpirit(4, 1);
            } else {
                SpendSpirit(8, 1);
            }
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
                flight_update::RecoverFlight(*this);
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
                return;
            }
            SetAction(kLand);
            Stop();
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
        if (LandingFromJump(*this)) {
            Land(*this);
            return;
        }
        HighJump(*this, 0, 18.5f, 0.55f);
        return;
    case 221:
        if (LandingFromJump(*this)) {
            Land(*this);
            return;
        }
        HighJump(*this, 10, 13.5f, 0.5f);
        return;
    case kEscapeDownBack:
        if (LandingFromJump(*this)) {
            Land(*this);
            return;
        }
        HighJump(*this, -10, 13.5f, 0.5f);
        return;
    case kEscapeForward:
        ForwardDash(*this, true);
        return;
    case kEscapeBack:
        BackDash(*this);
        return;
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
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (sequence) {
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
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (sequence) {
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
            Land(*this);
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
            Land(*this);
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
        int i;
        CheckLedge();
        if (sequence < 2 && !input.buttons[1]) {
            charging = false;
        }
        if (action_data[0] > 0) {
            ++action_data[0];
            if (!sequence) {
                if (action_data[0] % 10 == 1 && action_data[1] < 3) {
                    ButterflyFan(*this, 3, true, i);
                }
            } else {
                if (action_data[0] % 10 == 1 && action_data[1] < 4) {
                    ButterflyFan(*this, 2, true, i);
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
    case 404: {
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
    case 406:
        FanAttack(*this);
        return;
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
            EmitArc(*this, 3, 8, false);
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
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            SetSequence(2);
            FinishAirShot(*this);
            return;
        }
        HoldHeavy(*this);
        if (!sequence && action_data[0] == 1) {
            EmitArc(*this, 5, 5, false);
        }
        if (sequence == 1 && action_data[0] == 1) {
            EmitArc(*this, 3, 10, false);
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
        if (sequence == 2) {
            CheckLedge();
        }
        HoldHeavy(*this);
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            SetSequence(2);
            FinishAirShot(*this);
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                FireHeavy(*this, true);
            }
            if (EnteredFrame(*this, 15)) {
                gravity.y = 0.5f;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 4)) {
                FireHeavy(*this, false);
            }
            if (EnteredFrame(*this, 13)) {
                gravity.y = 0.5f;
            }
        }
        return;
    case 416: {
        if (sequence == 2) {
            CheckLedge();
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            SetSequence(2);
            FinishAirShot(*this);
            return;
        }
        HoldHeavy(*this);
        if (!sequence && action_data[0] == 1) {
            EmitArc(*this, 5, 5, true);
        }
        if (sequence == 1 && action_data[0] == 1) {
            EmitArc(*this, 3, 10, true);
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
        CheckLedge();
        skill_index = 0;
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                ButterflySpread(*this, false);
            }
        }
        return;
    case 501:
        CheckLedge();
        skill_index = 0;
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                ButterflySpread(*this, true);
            }
        }
        return;
    case 502:
        if (sequence == 2) {
            CheckLedge();
        }
        skill_index = 0;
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
            SetAction(kFalling);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                ButterflySpread(*this, false);
            }
            if (EnteredFrame(*this, 11)) {
                gravity.y = 0.4f;
            }
        }
        return;
    case 503:
        Butterflies(*this, true, true, false);
        return;
    case 505:
        Butterflies(*this, false, false, true);
        return;
    case 506:
        Butterflies(*this, true, false, true);
        return;
    case 507:
        Butterflies(*this, false, true, true);
        return;
    case 508:
        Butterflies(*this, true, true, true);
        return;
    case 510:
        Spiral(*this, false, false);
        return;
    case 511:
        Spiral(*this, true, false);
        return;
    case 512:
        Spiral(*this, false, true);
        return;
    case 513:
        Spiral(*this, true, true);
        return;
    case 520:
        SpiritWave(*this, 5, false);
        return;
    case 521:
        CheckLedge();
        skill_index = 1;
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 6)) {
                collision = AttackObject::kHitContact;
                float args[3] = {0, 0, 0};
                Spawn(815, position.x + direction * 95, position.y + 150, direction, 1, args, 3);
                args[2] = 1;
                for (int i = 0; i < 40; i += 8) {
                    args[0] = static_cast<float>(i) - 16;
                    Spawn(815, position.x + direction * 95, position.y + 150,
                          direction, 1, args, 3);
                }
                PlayCharacterSound(12);
                GainCardGauge(50);
                SpendSpirit(200, 120);
            }
        }
        return;
    case 522:
        SpiritWave(*this, 5, true);
        return;
    case 523:
        SpiritWave(*this, 8, true);
        return;
    case 525:
        SpiritColumn(*this);
        return;
    case 526:
        SpiritColumn(*this);
        return;
    case 540:
        SpiritRing(*this, 4);
        return;
    case 541:
        SpiritRing(*this, 0);
        return;
    case 545:
        HoldSpirit(*this, false);
        return;
    case 546:
        HoldSpirit(*this, true);
        return;
    case 560:
        ButterflyDash(*this, false);
        return;
    case 561:
        ButterflyDash(*this, true);
        return;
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
                SpawnPetal(*this, 80, 40);
            }
            if (EnteredFrame(*this, 3)) {
                SpawnPetal(*this, 95, 230);
            }
            if (EnteredFrame(*this, 4)) {
                SpawnPetal(*this, 20, 290);
            }
            if (EnteredFrame(*this, 5)) {
                SpawnPetal(*this, -80, 250);
            }
            if (EnteredFrame(*this, 6)) {
                SpawnPetal(*this, -110, 160);
            }
        }
        if (sequence == 1 && sequence_time >= 50) {
            SetAction(Character::kFalling);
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
        if (sequence == 2 && sequence_time >= 48) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 2)) {
            sequence_time = 0;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 2)) {
                CastWithTimeStop(*this, 0, 125);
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
        if (sequence == 1 && sequence_time >= 48) {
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
                CastWithTimeStop(*this, -40, 150);
            }
            if (EnteredFrame(*this, 3)) {
                speed.x = action_values[0];
                speed.y = action_values[1];
            }
        }
        if (sequence == 2 && EnteredFrame(*this, 1)) {
            gravity.y = 0.2f;
        }
        return;
    }
    case 602:
        ForwardSpell(*this, 852);
        return;
    case 603:
        CheckLedge();
        SetSpellBackground(2, 2);
        if (sequence == 2 && action_data[1] >= 60) {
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
                CastWithTimeStop(*this, 0, 125);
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
            CastWithTimeStop(*this, 10, 130);
        }
        return;
    case 605:
        ForwardSpell(*this, 855);
        return;
    case 606:
        CircleSpell(*this);
        return;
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
        if (sequence == 3 || sequence == 4) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(5);
                Stop();
                position.y = GroundHeight();
                return;
            }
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
            CastWithTimeStop(*this, -40, 153);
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
            CastWithTimeStop(*this, 0, 150);
        }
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
        story::Dash(*this, false);
        return;
    case 708:
        story::Backstep(*this, true, false);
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
    // Story slam. The dive animation depends on difficulty while the three
    // landing sequences share the same impact, dust and camera motion.
    case 710:
        if (sequence <= 2 || sequence == 5 || sequence == 6 ||
            sequence == 8 || sequence == 10) {
            CheckLedge();
        }
        if (Charge(*this)) {
            return;
        }
        if (sequence == 3) {
            speed.y -= 0.2f;
            if (speed.y < 0) {
                speed.x = 0;
            }
            speed.x *= 0.96f;
            if (sequence_time >= action_data[0]) {
                collision = AttackObject::kNoContact;
                collision_limit = 1;
                speed.y = -25;
                PlayCharacterSound(2);
                if (g_Difficulty == 2) {
                    SetSequence(7);
                    return;
                }
                if (g_Difficulty == 3) {
                    SetSequence(9);
                    return;
                }
                NextSequence();
                return;
            }
        }
        if (sequence == 4 || sequence == 7 || sequence == 9) {
            speed.y -= 1.25f;
            if (IsLanding()) {
                StoryImpact(*this, 900);
                NextSequence();
                ShakeCamera(10);
                return;
            }
        }
        if (sequence == 6 && sequence_time >= 60) {
            SetAction(kIdle);
            return;
        }
        if (Advance()) {
            SetSequence(6);
        }
        if (EnteredSequence(*this, 7)) {
            SetAction(kIdle);
        }
        if (EnteredSequence(*this, 9)) {
            SetSequence(6);
        }
        if (EnteredSequence(*this, 1)) {
            switch (g_Difficulty) {
            case 3:
                action_data[0] = 60;
                action_data[1] = 120;
                action_values[0] = 20;
                break;
            case 2:
                action_data[0] = 90;
                action_data[1] = 150;
                action_values[0] = 10;
                break;
            case 1:
                action_data[0] = 90;
                action_data[1] = 150;
                action_values[0] = 3;
                break;
            case 0:
                action_data[0] = 120;
                action_data[1] = 180;
                action_values[0] = 0;
                break;
            }
        }
        if (EnteredSequence(*this, 3)) {
            speed.y = 15;
            speed.x = RandomRange(250) * 0.1f + 12.5f;
        }
        return;
    case 720:
        Story720(*this);
        return;
    // The wall reflection stores its impact velocity for the second hop.
    case 730:
        if (Charge(*this)) {
            return;
        }
        if (sequence == 3) {
            if (!frame && !frame_time) {
                collision = AttackObject::kNoContact;
            }
            if ((direction == 1 && WallDirection() == -1) ||
                (direction == -1 && WallDirection() == 1)) {
                PlayCharacterSound(1);
                ShakeCamera(10);
                speed.x = -3;
                speed.y = 10;
                gravity.y = 0.2f;
                NextSequence();
                float args[3];
                Scatter(*this, args, true);
                return;
            }
        }
        if (sequence == 4) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                PlayCharacterSound(0);
                action_values[0] = speed.x;
                action_values[1] = speed.y;
                Stop();
                ShakeCamera(10);
                ImpactDust(*this);
                SetSequence(5);
                return;
            }
        }
        if (sequence == 6) {
            speed.y -= 0.2f;
            speed.x += 0.1f;
            if (speed.x > 0) {
                speed.x = 0;
            }
            if (IsLanding()) {
                position.y = GroundHeight();
                PlayCharacterSound(0);
                Stop();
                ShakeCamera(2);
                SetSequence(7);
                return;
            }
        }
        if (sequence == 8 && sequence_time >= action_data[1]) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            switch (g_Difficulty) {
            case 3:
                action_data[0] = 40;
                action_data[1] = 60;
                action_values[2] = 40;
                action_values[3] = 1;
                action_data[3] = 180;
                action_values[4] = 35;
                collision_limit = 6;
                break;
            case 2:
                action_data[0] = 60;
                action_data[1] = 90;
                action_values[2] = 30;
                action_values[3] = 2;
                action_data[3] = 160;
                action_values[4] = 32.5f;
                collision_limit = 5;
                break;
            case 1:
                action_data[0] = 90;
                action_data[1] = 120;
                action_values[2] = 20;
                action_values[3] = 3;
                action_data[3] = 100;
                action_values[4] = 30;
                collision_limit = 4;
                break;
            case 0:
                action_data[0] = 150;
                action_data[1] = 180;
                action_values[2] = 10;
                action_values[3] = 4;
                action_data[3] = 40;
                action_values[4] = 27.5f;
                collision_limit = 2;
                break;
            }
        }
        if (EnteredSequence(*this, 3)) {
            speed.x = RandomRange(50) * 0.1f + action_values[4];
        }
        Rebound(*this);
        return;
    case 731:
        Story731(*this);
        return;
    case 740:
        Story740(*this);
        return;
    case 750:
        FinalJump(*this, 750);
        return;
    case 751:
        FinalQuake(*this, 751, 940, 9);
        return;
    case 752:
        FinalJump(*this, 752);
        return;
    case 753:
        FinalQuake(*this, 753, 941, 10);
        return;
    case 754:
        FinalJump(*this, 754);
        return;
    case 755:
        FinalQuake(*this, 755, 942, 11);
        return;
    case 756:
        Story756(*this);
        return;
    case 770:
        story::AdvanceStory(*this);
        if (sequence_time >= 110) {
            SetAction(kIdle);
            return;
        }
        if (sequence_time == 20) {
            ShowCard(*this, false);
        }
        return;
    case 771:
        Advance();
        if (sequence_time >= 170) {
            SetAction(kIdle);
            float args[3] = {0, 0, 0};
            Spawn(949, position.x, position.y, direction, -1, args, 3);
            return;
        }
        if (sequence_time == 80) {
            ShowCard(*this, true);
        }
        return;
    case 780:
        if (!sequence) {
            speed.y -= 1.25f;
            if (IsLanding()) {
                StoryImpact(*this, 981);
                NextSequence();
                ShakeCamera(10);
            }
        }
        story::AdvanceStory(*this);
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
        AdvanceOrIdle(*this);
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
