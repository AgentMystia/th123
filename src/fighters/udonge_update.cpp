#include "fighters/udonge.h"

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/flight_update.h"
#include "fighters/udonge_attacks.h"
#include "fighters/udonge_skills.h"
#include "fighters/udonge_spells.h"
#include "fighters/udonge_story.h"
#include "fighters/spell_update.h"
#include "fighters/story_update.h"

namespace {

using namespace action_update;

// The effect objects track the fighter independently. Register the front image
// first so a spell casting both images on the same tick keeps their order.
__forceinline void SpawnImages(Udonge& fighter, bool both) {
    if (!fighter.image_count) {
        fighter.image_count = 1;
        float args[3] = { 0, fighter.image_spacing, 0 };
        fighter.Spawn(847, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
    }
    if (fighter.image_count == 1 && (both || fighter.skill_levels[6] >= 3)) {
        fighter.image_count = 2;
        float args[3] = { 0, -fighter.image_spacing, 0 };
        fighter.Spawn(847, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
    }
}

__forceinline bool EndsSpell(const Udonge& fighter, int spell) {
    if (fighter.action >= 600 && fighter.action <= 689) {
        return fighter.action != spell || (!fighter.sequence && !fighter.frame);
    }
    return false;
}

__forceinline void UpdateImages(Udonge& fighter) {
    if (fighter.image_spell_time > 0) {
        fighter.card_gain_scale = 0;
        if (!fighter.time_stop) {
            --fighter.image_spell_time;
        }
        if (EndsSpell(fighter, 610)) {
            fighter.image_spell_time = 0;
        }
        SpawnImages(fighter, true);
    } else {
        fighter.image_spell_time = 0;
        if (fighter.image_time > 0) {
            if (!fighter.time_stop) {
                --fighter.image_time;
            }
            SpawnImages(fighter, false);
        } else {
            fighter.image_count = 0;
        }
    }
}

__forceinline void FadeImage(Udonge& fighter) {
    if (!fighter.IsHit() && fighter.action <= Character::kLastNormal &&
        !fighter.IsGuarding()) {
        fighter.opacity_scale -= 0.05f;
        if (fighter.opacity_scale <= 0) {
            fighter.opacity_scale = 0;
        }
    } else if (fighter.opacity_scale >= 0.5f) {
        fighter.opacity_scale -= 0.05f;
        if (fighter.opacity_scale <= 0.5f) {
            fighter.opacity_scale = 0.5f;
        }
    } else {
        fighter.opacity_scale += 0.05f;
        if (fighter.opacity_scale >= 0.5f) {
            fighter.opacity_scale = 0.5f;
        }
    }
}

__forceinline void UpdateOpacity(Udonge& fighter) {
    if (fighter.fade_spell_time > 0) {
        fighter.card_gain_scale = 0;
        ++fighter.projectile_immunity;
        if (!fighter.time_stop) {
            --fighter.fade_spell_time;
        }
        if (EndsSpell(fighter, 611)) {
            fighter.fade_spell_time = 0;
        }
        FadeImage(fighter);
    } else if (fighter.fade_time > 0) {
        ++fighter.projectile_immunity;
        if (!fighter.time_stop) {
            --fighter.fade_time;
        }
        FadeImage(fighter);
    } else if (fighter.opacity_scale < 1) {
        fighter.opacity_scale += 0.05f;
        if (fighter.opacity_scale > 1) {
            fighter.opacity_scale = 1;
        }
    }
    if (fighter.action == Character::kDashForward && fighter.sequence == 2 &&
        fighter.opacity_scale >= 0) {
        fighter.opacity_scale -= 0.15f;
        if (fighter.opacity_scale <= 0) {
            fighter.opacity_scale = 0;
        }
    }
}

__forceinline void GuardPair(Udonge& fighter, int offset, int height, float* args) {
    args[1] = 0;
    fighter.Spawn(998, fighter.position.x + offset * fighter.direction,
                  fighter.position.y + height, fighter.direction, 1, args, 3);
    args[1] = 1;
    fighter.Spawn(998, fighter.position.x + (offset + 40) * fighter.direction,
                  fighter.position.y + height, fighter.direction, 1, args, 3);
}

__forceinline void DoubleGuardEffect(Udonge& fighter) {
    if (fighter.action > Character::kLastHit && fighter.action < 159 &&
        !fighter.guard_effect_active) {
        fighter.guard_effect_active = 1;
        float args[3];
        args[0] = 0;
        args[2] = 0;
        if (fighter.action > Character::kLastHit && fighter.action < 154) {
            GuardPair(fighter, 20, 130, args);
        }
        if (fighter.action > 153 && fighter.action < 158) {
            GuardPair(fighter, 30, 80, args);
        }
        if (fighter.action == Character::kAirGuardAction) {
            GuardPair(fighter, 30, 150, args);
        }
    }
}

__forceinline void BoostParticle(Udonge& fighter) {
    float args[3] = { 0, 0, 5 };
    fighter.Spawn(859, fighter.position.x + RandomRange(200) - 100,
                  fighter.position.y + RandomRange(100) - 50, fighter.direction, 1, args, 3);
}

__forceinline void UpdateBoost(Udonge& fighter) {
    if (fighter.boost_level) {
        if (fighter.boost_level > 4) {
            fighter.boost_level = 4;
        }
        switch (fighter.boost_level) {
        case 1:
            fighter.attack_scale *= 1.05f;
            fighter.defense_scale *= 0.95f;
            break;
        case 2:
            fighter.attack_scale *= 1.125f;
            fighter.defense_scale *= 0.875f;
            break;
        case 3:
            fighter.attack_scale *= 1.25f;
            fighter.defense_scale *= 0.8f;
            break;
        case 4:
            fighter.attack_scale *= 1.35f;
            fighter.defense_scale *= 0.7f;
            break;
        }
        if (fighter.boost_frame % 30 == 0) {
            float args[3] = { 0, 0, 4 };
            fighter.Spawn(859, fighter.position.x, fighter.position.y + 100,
                          fighter.direction, 1, args, 3);
        }
        if (fighter.boost_level > 1 && fighter.boost_frame % 45 == 0) {
            BoostParticle(fighter);
        }
        if (fighter.boost_level > 2 && fighter.boost_frame % 40 == 0) {
            BoostParticle(fighter);
        }
        ++fighter.boost_frame;
    } else {
        fighter.boost_frame = 0;
    }
}

__forceinline void WakeupRollFromFrame(Udonge& fighter, float x) {
    if ((!fighter.sequence && fighter.frame <= 2) || fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    if (fighter.sequence < 3) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(3);
            return;
        }
    }
    if (FinishWakeup(fighter)) {
        return;
    }
    if (fighter.sequence == 3 && fighter.frame == 2 && !fighter.frame_time) {
        FaceAfterWakeup(fighter);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.y = 4.5f;
        fighter.speed.x = x;
        fighter.gravity.y = 0.35f;
    }
}

// The escape and ordinary dashes have different windows for stopping.
// Only the ordinary forward dash can become a jump before it slows.
__forceinline void ForwardDash(Udonge& fighter, bool escape) {
    fighter.CheckLedge();
    fighter.preserve_speed = true;
    fighter.Advance();
    if (escape ? fighter.sequence == 1 : fighter.sequence >= 1) {
        DashDust(fighter, false);
        if (!escape && fighter.input.vertical < 0) {
            if (fighter.input.horizontal * fighter.direction > 0) {
                fighter.SetAction(212);
            } else {
                fighter.SetAction(211);
            }
            return;
        }
        ++fighter.action_data[0];
        if ((fighter.direction * fighter.input.horizontal <= 0 &&
             fighter.action_data[0] > (escape ? 15 : 5)) ||
            fighter.action_data[0] > (escape ? 45 : 60)) {
            fighter.SetAction(Character::kDashStop);
            return;
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetHorizontalSpeed(escape ? 4.5f : 9.0f);
        DashBurst(fighter, 80, 80);
    }
}

__forceinline void AccelerateFlight(Udonge& fighter) {
    fighter.action_values[0] += 0.3f;
    if (fighter.action_values[0] > 12) {
        fighter.action_values[0] = 12;
    }
}

} // namespace

void Udonge::Update() {
    using namespace action_update;
    using namespace udonge_update;

    if (position.y <= GroundHeight() &&
        !(attack_frame->frame_flags & CharacterFrameData::kAirborne)) {
        air_image_dash_used = false;
    }
    center_x = 0;
    center_y = 95;
    if (owner->hp <= 0) {
        image_spell_time = 0;
        fade_spell_time = 0;
    }
    UpdateImages(*this);
    UpdateOpacity(*this);
    DoubleGuardEffect(*this);
    UpdateBoost(*this);
    if (hp > 0) {
        channels.alpha = static_cast<unsigned char>(opacity * opacity_scale);
        if (opacity <= 235) {
            opacity += 20;
        } else {
            opacity = 255;
        }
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
        SetHorizontalSpeed(4);
        break;
    case kWalkBack:
        CheckLedge();
        SetHorizontalSpeed(-4);
        break;
    case kJump:
        Jump(*this, 0, 15, 0.6f);
        return;
    case kJumpForward:
        Jump(*this, 5, 15, 0.6f);
        return;
    case kJumpBack:
        Jump(*this, -5, 15, 0.6f);
        return;
    case kFalling:
    case 11: // Action 306 uses this falling animation after the kick.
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
        WakeupRollFromFrame(*this, 12.5f);
        return;
    case 198:
        WakeupRollFromFrame(*this, -12.5f);
        return;
    case kLastWakeup:
        CheckLedge();
        if (FinishWakeup(*this)) {
            return;
        }
        if (!sequence && frame == 11 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        return;

    case kDashForward:
        ForwardDash(*this, false);
        return;
    case kDashBack: {
        if ((!sequence && frame <= 1) || sequence == 3) {
            CheckLedge();
        }
        if (sequence == 2) {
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
            speed.x = 0;
            return;
        }
        if (!sequence && frame == 2 && !frame_time) {
            SetHorizontalSpeed(-12);
            speed.y = 4;
            gravity.y = 0.5f;
            BackDashBurst(*this, 80);
        }
        return;
    }
    case kAirDashForward: {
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
        if (!sequence && EnteredFrame(*this, 3)) {
            action_data[0] = 0;
            SetHorizontalSpeed(9);
            speed.y = 4;
            gravity.y = 0.5f;
            DashBurst(*this, 80, 110);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;
    }
    case kAirDashBack: {
        speed.y -= gravity.y;
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(kLand);
            return;
        }
        if (sequence < 3) {
            DashDust(*this, true);
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-9);
            speed.y = 4;
            gravity.y = 0.5f;
            BackDashBurst(*this, 120);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;
    }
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
    case kJumpCancel:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
        } else {
            HighJump(*this, 0, 20, 0.75f);
        }
        return;
    case kJumpCancelForward:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 8, 17.5f, 0.75f);
        return;
    case kJumpCancelBack:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, -8, 17.5f, 0.75f);
        return;
    case 211:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 2, 20, 0.75f);
        return;
    case 212:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 8.5f, 15.5f, 0.65f);
        return;
    // Flight and guard escapes
    case kFlight:
        if (Advance()) {
            TurnKeepingSpeed();
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 6)) {
            TurnKeepingSpeed();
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
            flight_update::Steer(*this, 0.5f, 1.5f);
            AccelerateFlight(*this);
            if (weather == kFreeGuardEscape) {
                SpendSpirit(5, 1);
            } else {
                SpendSpirit(10, 1);
            }
            flight_update::OrientSprite(*this);
            if (flight_update::Released(*this, 10)) {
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
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
        } else {
            HighJump(*this, 0, 20, 0.75f);
        }
        return;
    case 221:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 8, 17.5f, 0.75f);
        return;
    case kEscapeDownBack:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, -8, 17.5f, 0.75f);
        return;
    case kEscapeForward:
        ForwardDash(*this, true);
        return;
    case kEscapeBack: {
        if ((!sequence && frame <= 1) || sequence == 3) {
            CheckLedge();
        }
        if (sequence == 2) {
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
                position.y = GroundHeight();
                SetSequence(3);
                return;
            }
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            speed.x = 0;
            return;
        }
        if (!sequence && frame == 2 && !frame_time) {
            SetHorizontalSpeed(-12);
            speed.y = 4;
            gravity.y = 0.5f;
            BackDashBurst(*this, 80);
        }
        return;
    }
    case kEscapeAirBack: {
        speed.y -= gravity.y;
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(kLand);
            return;
        }
        if (sequence < 3) {
            DashDust(*this, true);
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-9);
            speed.y = 4;
            gravity.y = 0.5f;
            BackDashBurst(*this, 120);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;
    }
    case kEscapeAirForward: {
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
        if (!sequence && EnteredFrame(*this, 3)) {
            action_data[0] = 0;
            SetHorizontalSpeed(9);
            speed.y = 4;
            gravity.y = 0.5f;
            DashBurst(*this, 80, 110);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;
    }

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
        if (preserve_speed || frame >= 4) {
            BrakeSlide(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            StrikeEffect(*this, 849, 1);
        }
        if (EnteredFrame(*this, 5)) {
            PlayCharacterSound(0);
        }
        if (EnteredFrame(*this, 4)) {
            speed.x = 7.5f;
            preserve_speed = false;
        }
        return;
    case 302:
        ForwardStrike(*this);
        return;
    case 303:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (EnteredSequence(*this, 0)) {
            if (!preserve_speed) {
                Stop();
            }
            collision_limit = 1;
            collision = kNoContact;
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
        ChargedSweep(*this);
        return;
    case 305:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame > 5) {
            BrakeForward(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            StrikeEffect(*this, 849, 5);
            PlayCharacterSound(1);
        }
        return;
    case 306:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        if (Advance()) {
            SetAction(11);
        }
        if (EnteredFrame(*this, 4)) {
            PlayCommonSound(28);
        }
        return;
    case 307:
        if (!input.buttons[0]) {
            charging = false;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
        }
        if (!sequence) {
            if (EnteredFrame(*this, 5)) {
                StrikeEffect(*this, 849, 3);
            }
            if (EnteredFrame(*this, 6)) {
                KickAway(*this);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 2)) {
            KickAway(*this);
        }
        return;
    case 308:
        if (++action_data[0] <= 10) {
            opacity = 0;
        }
        if (!sequence) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(1);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        if (!input.buttons[0]) {
            charging = false;
        }
        if (Advance()) {
            SetAction(kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence && EnteredFrame(*this, 9)) {
            PlayCommonSound(28);
        }
        return;
    case 309:
        if (!input.buttons[0]) {
            charging = false;
        }
        if (sequence != 1) {
            speed.y -= gravity.y;
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 2)) {
            speed.y *= 0.25f;
        }
        if (!sequence && EnteredFrame(*this, 5)) {
            PlayCharacterSound(1);
            speed.x = 4;
            speed.y = 15;
            gravity.y = 0.5f;
            StrikeEffect(*this, 849, 7);
        }
        return;
    case 310:
        AirStrike(*this);
        return;
    case 320:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (EnteredFrame(*this, 0)) {
            preserve_speed = false;
            collision_limit = 1;
            collision = kNoContact;
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 2)) {
            PlayCommonSound(27);
            preserve_speed = false;
        }
        return;
    case 321:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (EnteredFrame(*this, 0)) {
            ResetContact(*this);
        }
        if (frame > 4) {
            BrakeForward(*this, 0.75f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            StrikeEffect(*this, 849, 1);
        }
        if (EnteredFrame(*this, 4)) {
            PlayCharacterSound(0);
            speed.x = 10;
            preserve_speed = false;
        }
        if (EnteredFrame(*this, 6)) {
            speed.x = 0;
        }
        return;
    case 322:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (EnteredFrame(*this, 0)) {
            ResetContact(*this);
        }
        if (frame >= 5) {
            BrakeForward(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            speed.x = 15;
            StrikeEffect(*this, 849, 5);
        }
        if (EnteredFrame(*this, 5)) {
            PlayCharacterSound(1);
            speed.x = 5;
            preserve_speed = false;
        }
        return;

    case 400:
        GroundPairs(*this, 76, 106, 80, 108, 0);
        return;
    case 401:
        GroundPairs(*this, 73, 138, 72, 136, -40);
        return;
    case 402:
        GroundPairs(*this, 70, 64, 70, 64, 0, true);
        return;
    case 404:
        if (sequence == 2) {
            CheckLedge();
        }
        if (!input.buttons[1]) {
            charging = false;
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                air_moves = 0;
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        EmitAirPairs(*this, false);
        return;
    case 406:
        if (sequence == 2) {
            CheckLedge();
        }
        if (!input.buttons[1]) {
            charging = false;
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                air_moves = 0;
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        EmitAirPairs(*this, true);
        return;
    case 408:
        GroundImageRush(*this);
        return;
    case 409: {
        if (EnteredSequence(*this, 0)) {
            gravity.y = 0.35f;
            preserve_speed = false;
            action_data[0] = 0;
            collision_limit = 1;
            collision = AttackObject::kNoContact;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            SetAction(Character::kLand);
            Stop();
            position.y = GroundHeight();
            return;
        }
        AdvanceOrFall(*this);
        return;
    }
    case 410: {
        if (EnteredSequence(*this, 0)) {
            collision = AttackObject::kHitContact;
            Stop();
            action_data[0] = 0;
            action_data[1] = 0;
            action_data[3] = 0;
            charging = true;
        }
        if (!input.buttons[2]) {
            charging = false;
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        const int x = 72;
        const int y = 95;
        const int low = -10;
        const int high = 10;
        if (!sequence) {
            if (EnteredFrame(*this, 3) && charging == 1) {
                CreateEffect(62, position.x - 46 * direction,
                             position.y + 128, direction, 1);
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 4)) {
                ShootBolts(*this, x, y, low, high, false, false);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 2)) {
            ShootBolts(*this, x, y, low, high, true, false);
        }
        return;
    }
    case 411: {
        if (EnteredSequence(*this, 0)) {
            collision = AttackObject::kHitContact;
            Stop();
            action_data[0] = 0;
            action_data[1] = 0;
            action_data[3] = 0;
            charging = true;
        }
        if (!input.buttons[2]) {
            charging = false;
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kIdle);
            return;
        }
        const int x = 66;
        const int y = 128;
        const int low = -50;
        const int high = -20;
        if (!sequence) {
            if (EnteredFrame(*this, 3) && charging == 1) {
                CreateEffect(62, position.x - 46 * direction,
                             position.y + 128, direction, 1);
                NextSequence();
                return;
            }
            if (EnteredFrame(*this, 4)) {
                ShootBolts(*this, x, y, low, high, false, false);
            }
        }
        if (sequence == 1 && EnteredFrame(*this, 2)) {
            ShootBolts(*this, x, y, low, high, true, false);
        }
        return;
    }
    case 412:
        LowWave(*this);
        return;
    case 414:
        if (!input.buttons[2]) {
            charging = false;
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                Stop();
                position.y = GroundHeight();
                return;
            }
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        EmitAirBolts(*this, false);
        return;
    case 415:
        if (!input.buttons[2]) {
            charging = false;
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                Stop();
                position.y = GroundHeight();
                return;
            }
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        EmitAirBolts(*this, false);
        return;
    case 416:
        if (!input.buttons[2]) {
            charging = false;
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                Stop();
                position.y = GroundHeight();
                return;
            }
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        EmitAirBolts(*this, true);
        return;
    case 418:
        LeapingRush(*this);
        return;

    case 500:
        GroundSkill(*this, 810, false);
        return;
    case 501:
        GroundSkill(*this, 810, true);
        return;
    case 505:
        GroundSkill(*this, 811, false);
        return;
    case 506:
        GroundSkill(*this, 811, true);
        return;
    case 507:
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                Stop();
                position.y = GroundHeight();
                return;
            }
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        if (sequence) {
            return;
        }
        ReleaseAirSkill(*this, false);
        return;
    case 508:
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(2);
                Stop();
                position.y = GroundHeight();
                return;
            }
        }
        if (Advance()) {
            SetAction(Character::kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        if (sequence) {
            return;
        }
        ReleaseAirSkill(*this, true);
        return;
    case 510:
        GroundSkill(*this, 812, false);
        return;
    case 511:
        GroundSkill(*this, 812, true);
        return;
    case 520: {
        CheckLedge();
        if (!input.buttons[1]) {
            charging = false;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 4)) {
            SetAction(Character::kIdle);
        }
        if (!sequence) {
            if (frame == 6 && skill_levels[1] >= 1 &&
                frame_time >= 5) {
                NextFrame();
                return;
            }
            if (EnteredFrame(*this, 8)) {
                PlayCharacterSound(7);
                ReleaseSkill(*this);
                float args[3] = { 0.0f, 0.0f, 0 };
                if (skill_levels[1] >= 3) {
                    args[2] = 4;
                }
                Spawn(815, position.x + 60 * direction,
                      position.y + 108, direction, 1, args, 3);
            }
        }
        if (sequence == 2 && sequence_time >= 20) {
            NextSequence();
        }
        if (sequence == 4 && EnteredFrame(*this, 6)) {
            PlayCharacterSound(7);
            collision = AttackObject::kHitContact;
        }
        if (sequence == 6 && sequence_time >= 20) {
            NextSequence();
        }
        return;
    }
    case 521: {
        CheckLedge();
        if (!input.buttons[2]) {
            charging = false;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 4)) {
            SetAction(Character::kIdle);
        }
        if (!sequence) {
            if (frame == 2 && skill_levels[1] >= 2 &&
                frame_time >= 6) {
                NextFrame();
                return;
            }
            if (EnteredFrame(*this, 4)) {
                PlayCharacterSound(7);
                ReleaseSkill(*this);
                float args[3] = { -25.0f, -0.5f, 0 };
                if (skill_levels[1] >= 4) {
                    args[2] = 4;
                }
                Spawn(815, position.x + 20 * direction,
                      position.y + 145, direction, 1, args, 3);
            }
        }
        if (sequence == 2 && sequence_time >= 30) {
            NextSequence();
        }
        if (EnteredSequence(*this, 5)) {
            PlayCharacterSound(7);
            collision = AttackObject::kHitContact;
        }
        if (sequence == 6 && sequence_time >= 20) {
            NextSequence();
        }
        return;
    }
    case 525: {
        CheckLedge();
        CheckConeTrigger(*this, false);
        if (sequence == 1) {
            PulseCone(*this, 110, false);
            if (!charging || sequence_time >= 180) {
                NextSequence();
                action_data[0] = 0;
                return;
            }
        }
        ConeFocus(*this);
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 8)) {
            StartCone(*this, 110, false);
        }
        return;
    }
    case 526: {
        CheckLedge();
        CheckConeTrigger(*this, true);
        if (sequence == 1) {
            PulseCone(*this, 110, true);
            if (!charging || sequence_time >= 180) {
                NextSequence();
                action_data[0] = 0;
                return;
            }
        }
        ConeFocus(*this);
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 8)) {
            StartCone(*this, 110, true);
        }
        return;
    }
    case 527: {
        CheckConeTrigger(*this, false);
        speed.y -= gravity.y;
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(529);
            return;
        }
        if (sequence == 1) {
            PulseCone(*this, 140, false);
            if (!charging || sequence_time >= 180) {
                NextSequence();
                action_data[0] = 0;
                return;
            }
        }
        ConeFocus(*this);
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 3)) {
            gravity.y = 0.5f;
        }
        if (!sequence && EnteredFrame(*this, 6)) {
            StartCone(*this, 140, false);
        }
        return;
    }
    case 528: {
        CheckConeTrigger(*this, true);
        speed.y -= gravity.y;
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(529);
            return;
        }
        if (sequence == 1) {
            PulseCone(*this, 140, true);
            if (!charging || sequence_time >= 180) {
                NextSequence();
                action_data[0] = 0;
                return;
            }
        }
        ConeFocus(*this);
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 3)) {
            gravity.y = 0.5f;
        }
        if (!sequence && EnteredFrame(*this, 6)) {
            StartCone(*this, 140, true);
        }
        return;
    }
    case 529:
        CheckLedge();
        AdvanceOrIdle(*this);
        return;
    case 530:
        GroundArc(*this, false);
        return;
    case 531:
        GroundArc(*this, true);
        return;
    case 532:
        if (!input.buttons[1]) {
            charging = false;
        }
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
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        ReleaseAirArc(*this, false);
        return;
    case 533:
        if (!input.buttons[2]) {
            charging = false;
        }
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
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(Character::kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(Character::kFalling);
            return;
        }
        ReleaseAirArc(*this, true);
        return;
    case 540:
        PulseField(*this, false, false);
        return;
    case 541:
        PulseField(*this, false, true);
        return;
    case 545:
        PulseField(*this, true, false);
        return;
    case 546:
        PulseField(*this, true, true);
        return;
    case 550: {
        CheckLedge();
        if (!input.buttons[1]) {
            charging = false;
        }
        if (action_data[3] && !sequence) {
            graze_time = 2;
        }
        if (EnteredSequence(*this, 1)) {
            collision = AttackObject::kHitContact;
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 3) && skill_levels[10] >= 2) {
            NextFrame();
            return;
        }
        if (EnteredSequence(*this, 1)) {
            PlayCharacterSound(18);
            SpendSpirit(200, 120);
            GainCardGauge(50);
            float args[3] = { 0, 0, 0 };
            Spawn(822, position.x, position.y + 120, direction, 1, args, 3);
        }
        if (sequence == 1 && sequence_time >= 18) {
            NextSequence();
        }
        return;
    }
    case 551: {
        CheckLedge();
        if (!input.buttons[1]) {
            charging = false;
        }
        if (action_data[3] && !sequence) {
            graze_time = 2;
        }
        if (EnteredSequence(*this, 1)) {
            collision = AttackObject::kHitContact;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            PlayCharacterSound(18);
            SpendSpirit(200, 120);
            GainCardGauge(50);
            float args[3] = { 0, 0, 0 };
            Spawn(822, position.x, position.y + 120, direction, 1, args, 3);
        }
        if (sequence == 1 && sequence_time >= 25) {
            NextSequence();
        }
        return;
    }
    case 560: {
        if (!input.buttons[1]) {
            charging = false;
        }
        if (!sequence) {
            CheckLedge();
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(Character::kLand);
            return;
        }
        if (sequence == 1 || sequence == 2) {
            if (channels.alpha <= 245) {
                channels.alpha += 10;
            } else {
                channels.alpha = 255;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            action_values[0] = position.x;
            action_values[1] = position.y;
            channels.alpha = 0;
            PlayCharacterSound(9);
            collision = AttackObject::kHitContact;
            speed.x = -4;
            speed.y = 13.5f;
            gravity.y = 0.45f;
            SpendSpirit(200, 120);
            GainCardGauge(50);
            float args[3] = { 0, 0, 0.0f };
            Spawn(825, position.x, position.y, direction, 1, args, 3);
        }
        return;
    }
    case 561:
        FadingImage(*this, false);
        return;
    case 565: {
        if (!input.buttons[1]) {
            charging = false;
        }
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence == 1) {
            ExpandImages(*this, false);
            if (action_data[0] >= 20) {
                action_values[0] -= 40;
                if (action_values[0] < 0) {
                    action_values[0] = 0;
                    NextSequence();
                    return;
                }
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            StartSpread(*this, false);
        }
        return;
    }
    case 566: {
        if (!input.buttons[1]) {
            charging = false;
        }
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence == 1) {
            ExpandImages(*this, false);
            if (action_data[0] >= 20) {
                action_values[0] -= 40;
                if (action_values[0] < 0) {
                    action_values[0] = 0;
                    NextSequence();
                    return;
                }
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            StartSpread(*this, true);
        }
        return;
    }
    case 567: {
        if (!input.buttons[1]) {
            charging = false;
        }
        if (sequence == 4) {
            CheckLedge();
        }
        speed.y -= gravity.y;
        if (sequence < 4 && IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetSequence(4);
            return;
        }
        if (sequence == 1) {
            ExpandImages(*this, false);
            if (action_data[0] >= 20) {
                action_values[0] -= 40;
                if (action_values[0] < 0) {
                    action_values[0] = 0;
                    NextSequence();
                    return;
                }
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            StartSpread(*this, false);
        }
        if (EnteredSequence(*this, 4)) {
            SetAction(Character::kFalling);
            return;
        }
        if (sequence == 2 && EnteredFrame(*this, 6)) {
            gravity.y = 0.5f;
        }
        return;
    }
    case 568: {
        if (!input.buttons[1]) {
            charging = false;
        }
        if (sequence == 4) {
            CheckLedge();
        }
        speed.y -= gravity.y;
        if (sequence < 4 && IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetSequence(4);
            return;
        }
        if (sequence == 1) {
            ExpandImages(*this, false);
            if (action_data[0] >= 20) {
                action_values[0] -= 40;
                if (action_values[0] < 0) {
                    action_values[0] = 0;
                    NextSequence();
                    return;
                }
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            StartSpread(*this, true);
        }
        if (EnteredSequence(*this, 4)) {
            SetAction(Character::kFalling);
            return;
        }
        if (sequence == 2 && EnteredFrame(*this, 6)) {
            gravity.y = 0.5f;
        }
        return;
    }
    case 570: {
        if (!input.buttons[1]) {
            charging = false;
        }
        if (sequence == 1) {
            SetVelocity(-40.0f, action_values[1] * 1.25f);
            ExpandImages(*this, true);
            int duration = 10;
            // The ground version checks the three upgrade tiers separately.
            if (skill_levels[11] >= 2) {
                duration = 5;
            }
            if (skill_levels[11] >= 3) {
                duration = 5;
            }
            if (skill_levels[11] >= 4) {
                duration = 5;
            }
            if (action_data[0] >= duration) {
                FinishImageDash(*this);
                return;
            }
        }
        if (Advance()) {
            SetAction(Character::kFalling);
            TurnKeepingSpeed();
        }
        if (EnteredSequence(*this, 1)) {
            StartImageDash(*this, false);
        }
        return;
    }
    case 571: {
        if (!input.buttons[2]) {
            charging = false;
        }
        if (sequence == 1) {
            SetVelocity(-140.0f, action_values[1] * 1.25f);
            ExpandImages(*this, true);
            int duration = 10;
            // The ground version checks the three upgrade tiers separately.
            if (skill_levels[11] >= 2) {
                duration = 5;
            }
            if (skill_levels[11] >= 3) {
                duration = 5;
            }
            if (skill_levels[11] >= 4) {
                duration = 5;
            }
            if (action_data[0] >= duration) {
                FinishImageDash(*this);
                return;
            }
        }
        if (Advance()) {
            SetAction(Character::kFalling);
            TurnKeepingSpeed();
        }
        if (EnteredSequence(*this, 1)) {
            StartImageDash(*this, true);
        }
        return;
    }
    case 572: {
        if (!input.buttons[1]) {
            charging = false;
        }
        if (sequence == 1) {
            SetVelocity(-40.0f, action_values[1] * 1.25f);
            ExpandImages(*this, true);
            int duration = 10;
            if (skill_levels[11] >= 4) {
                duration = 5;
            }
            if (action_data[0] >= duration) {
                FinishImageDash(*this);
                return;
            }
        }
        if (Advance()) {
            air_image_dash_used = true;
            SetAction(Character::kFalling);
            TurnKeepingSpeed();
        }
        if (EnteredSequence(*this, 1)) {
            StartImageDash(*this, false);
        }
        return;
    }
    case 573: {
        if (!input.buttons[2]) {
            charging = false;
        }
        if (sequence == 1) {
            SetVelocity(-140.0f, action_values[1] * 1.25f);
            ExpandImages(*this, true);
            int duration = 10;
            if (skill_levels[11] >= 4) {
                duration = 5;
            }
            if (action_data[0] >= duration) {
                FinishImageDash(*this);
                return;
            }
        }
        if (Advance()) {
            air_image_dash_used = true;
            SetAction(Character::kFalling);
            TurnKeepingSpeed();
        }
        if (EnteredSequence(*this, 1)) {
            StartImageDash(*this, true);
        }
        return;
    }

    case 600:
        CheckLedge();
        SetSpellBackground(0, 2);
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            CastWithTimeStop(*this, -45, 143);
        }
        CastStraight(*this, false);
        return;
    case 602:
        SetSpellBackground(0, 2);
        if (sequence == 1 && sequence_time >= 30) {
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        CastRing(*this, false);
        return;
    case 603:
        RepeatingSpell(*this);
        return;
    case 604:
        RisingSpell(*this);
        return;
    case 605:
        if (sequence > 0 || (!sequence && frame >= 7)) {
            SetSpellBackground(0, 2);
        }
        if (sequence == 1) {
            if (sequence_time >= 120) {
                NextSequence();
                return;
            }
            if (sequence_time % 5 == 0) {
                if (!sequence_time) {
                    PlayCharacterSound(50);
                }
                if (action_data[0] <= 15) {
                    float args[3] = { 0, 0, 0 };
                    if (action_data[0] == 15) {
                        PlayCharacterSound(51);
                        args[2] = 1;
                    }
                    Spawn(855, position.x, position.y + 130,
                          direction, 1, args, 3);
                    ++action_data[0];
                }
            }
        }
        AdvanceOrIdle(*this);
        CastPulse(*this, false);
        return;
    case 606:
        ScatteredSpell(*this);
        return;
    case 607:
        DoubleSpell(*this);
        return;
    case 608:
        HighAngleSpell(*this);
        return;
    case 609: {
        if (sequence <= 2) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                // The impact action stores hundredths after truncating velocity.
                action_data[0] = static_cast<short>(speed.x) * 100;
                action_data[1] = static_cast<short>(speed.y) * 100;
                Stop();
                position.y = 0;
                SetAction(97);
                ShakeCamera(5);
                PlayCommonSound(22);
                return;
            }
        }
        SetSpellBackground(0, 2);
        if (sequence == 1 && sequence_time >= 45) {
            if (action_data[0] == 1) {
                boost_level = 0;
                ShakeCamera(10);
                float args[3] = { 0, 0, 6 };
                Spawn(859, position.x, position.y + 100,
                      direction, 1, args, 3);
                SetSequence(3);
                PlayCharacterSound(56);
                speed.x = -30;
                speed.y = 15;
                gravity.y = 0.5f;
                return;
            }
            NextSequence();
            return;
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 3)) {
            CastWithTimeStop(*this, 35, 160);
        }
        if (EnteredSequence(*this, 1)) {
            if (boost_level <= 2) {
                ++boost_level;
            } else {
                action_data[0] = 1;
            }
            PlayCharacterSound(54);
            float args[3] = { 0, 0, 0 };
            Spawn(859, position.x, position.y + 100,
                  direction, 1, args, 3);
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(Character::kIdle);
        }
        return;
    }
    case 610:
        FieldSpell(*this, false);
        return;
    case 611:
        FieldSpell(*this, true);
        return;
    case 650:
        SetSpellBackground(0, 2);
        speed.y -= gravity.y;
        if (sequence == 2 && LandAfterCard(*this)) {
            return;
        }
        AdvanceOrFall(*this);
        if (sequence) {
            return;
        }
        if (EnteredFrame(*this, 4)) {
            CastWithTimeStop(*this, -10, 145);
            Stop();
        }
        CastStraight(*this, true);
        return;
    case 652:
        SetSpellBackground(0, 2);
        if (sequence == 1 && sequence_time >= 30) {
            NextSequence();
            gravity.y = 0.5f;
            return;
        }
        if (sequence == 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetAction(kLand);
                return;
            }
        }
        AdvanceOrFall(*this);
        CastRing(*this, true);
        return;
    case 655:
        if (sequence > 0 || (!sequence && frame >= 7)) {
            SetSpellBackground(0, 2);
        }
        if (sequence == 1) {
            if (sequence_time >= 120) {
                NextSequence();
                gravity.y = 0.5f;
                return;
            }
            if (sequence_time % 5 == 0) {
                if (!sequence_time) {
                    PlayCharacterSound(50);
                }
                if (action_data[0] <= 15) {
                    float args[3] = { 0, 0, 0 };
                    if (action_data[0] == 15) {
                        PlayCharacterSound(51);
                        args[2] = 1;
                    }
                    Spawn(855, position.x, position.y + 130,
                          direction, 1, args, 3);
                    ++action_data[0];
                }
            }
        }
        if (sequence >= 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Land(*this);
                return;
            }
        }
        AdvanceOrFall(*this);
        CastPulse(*this, true);
        return;
    case 695:
        SystemCard(*this, 5);
        return;
    case 696:
        CheckLedge();
        if (EnteredFrame(*this, 0)) {
            if (!preserve_speed) {
                Stop();
            }
            collision_limit = 1;
            collision = kNoContact;
        }
        if (frame >= 5) {
            BrakeForward(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            speed.x = 15;
        }
        if (EnteredFrame(*this, 5)) {
            PlayCharacterSound(1);
            speed.x = 5;
            preserve_speed = false;
        }
        return;

    case 710:
        MirrorPattern(*this);
        return;
    case 725:
        PulsePattern(*this);
        return;
    case 726:
        ConePattern(*this);
        return;
    case 730:
        DecoyPattern(*this);
        return;
    case 770:
        story::ShowCard(*this, 5);
        return;
    case 795:
        story::Fall(*this, false);
        return;
    case 797:
        Appear(*this, false);
        return;
    case 798:
        Appear(*this, true);
        return;

    default:
        UpdateCommonAction();
        return;
    }
    Advance();
}
