#include "fighters/utsuho.h"

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/flight_update.h"
#include "fighters/spell_update.h"
#include "fighters/story_defense.h"
#include "fighters/story_update.h"

#include <math.h>
#pragma inline_depth(0)
#include "fighters/utsuho_shots.h"
#include "fighters/utsuho_skills.h"
#include "fighters/utsuho_spells.h"
#include "fighters/utsuho_story.h"

using namespace utsuho_update;

using namespace action_update;
using namespace flight_update;

namespace {

__forceinline void UpdateStoryArmor(Utsuho& fighter) {
    if (fighter.cards >= 1) {
        switch (fighter.hand[0].id) {
        case 0:
        case 1:
        case 2:
        case 3:
            story::ApplyArmor(fighter, 0.25f, 2, 4, 8);
            break;
        case 4:
        case 5:
        case 6:
        case 7:
            story::ApplyArmor(fighter, 0.25f, 1.5f, 3, 9);
            break;
        case 8:
        case 9:
        case 10:
        case 11:
            story::ApplyArmor(fighter, 0.25f, 1, 3, 6);
            break;
        case 12:
        case 13:
        case 14:
        case 15:
            story::ApplyArmor(fighter, 0.25f, 1, 6, 9);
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

__forceinline void UpdateTint(Utsuho& fighter) {
    if (!fighter.yellow_tint_time && !fighter.rainbow_time) {
        if (fighter.glow_intensity > 0) {
            if (fighter.render_mode != kGrayscale) {
                if (fighter.render_mode == kNormal) {
                    fighter.render_mode = kColor;
                }
                fighter.mode_color.blue = 0;
                fighter.mode_color.green = fighter.mode_color.red =
                    static_cast<unsigned char>(fighter.glow_intensity);
            }
        } else if (fighter.render_mode != kGrayscale && fighter.render_mode != kNormal) {
            fighter.render_mode = kNormal;
        }
    }
}

__forceinline void Wakeup(Utsuho& fighter, float speed) {
    fighter.CheckLedge();
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        if (fighter.input.vertical > 0) {
            fighter.SetAction(Character::kStartCrouch);
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = speed;
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.speed.x = 0;
        FaceAfterWakeup(fighter);
    }
}

__forceinline void BrakeDash(Utsuho& fighter, float step) {
    if (fighter.speed.x > 12) {
        fighter.speed.x -= step;
        if (fighter.speed.x < 12) {
            fighter.speed.x = 12;
        }
    }
}

__forceinline void BrakeBackDash(Utsuho& fighter) {
    if (fighter.speed.x < -12) {
        fighter.speed.x += 0.5f;
        if (fighter.speed.x > -12) {
            fighter.speed.x = -12;
        }
    }
}

} // namespace


void Utsuho::Update() {
    if (opponent->time_stop <= 0) {
        background_offset += 0.25f;
    }
    if (background_offset > 255) {
        background_offset -= 255;
    }
    center_x = 0;
    center_y = 106;
    if (control_mode == kStoryOpponent) {
        UpdateStoryArmor(*this);
    }
    UpdateTint(*this);
    if (barrier_time > 0) {
        --barrier_time;
        guard_lock = 2;
        if (action >= 600 && action <= 689 && action != 616) {
            barrier_time = 0;
        }
        if (action == 616 && !sequence && !frame) {
            barrier_time = 0;
        }
        if (hp <= 0 || opponent->hp <= 0) {
            barrier_time = 0;
        }
        if (barrier_time <= 0) {
            guard_lock = 0;
        }
    }
    GuardEffect(*this, 57, 94, 60, 100);
    if (hit_stop || opponent->time_stop) {
        return;
    }

    switch (action) {
    case 0:
        CheckLedge();
        if (speed.x == 0) {
            preserve_speed = false;
        }
        BrakeOnGround(*this);
        break;

    case 1:
        CheckLedge();
        BrakeOnGround(*this);
        if (Advance() && !frame) {
            SetAction(2);
        }
        return;

    case 2:
        CheckLedge();
        BrakeOnGround(*this);
        break;

    case 3:
        CheckLedge();
        BrakeOnGround(*this);
        if (Advance() && !frame) {
            SetAction(0);
        }
        return;

    case 4:
        CheckLedge();
        SetHorizontalSpeed(3);
        break;

    case 5:
        CheckLedge();
        SetHorizontalSpeed(-3);
        break;

    case 6:
        Jump(*this, 0, 13, 0.3f);
        return;

    case 7:
        Jump(*this, 3, 13, 0.3f);
        return;

    case 8:
        Jump(*this, -3, 13, 0.3f);
        return;

    case 9:
        if (gravity.y == 0) {
            gravity.y = 0.6f;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        break;

    case 10:
        CheckLedge();
        Stop();
        if (Advance()) {
            if (!input.vertical) {
                SetAction(0);
            } else {
                SetAction(2);
            }
        }
        return;

    case 197:
        Wakeup(*this, 15);
        return;

    case 198:
        Wakeup(*this, -15);
        return;

    case 199:
        CheckLedge();
        if (FinishWakeup(*this)) {
            return;
        }
        if (!sequence && frame == 3 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        return;

    case 200:
        CheckLedge();
        preserve_speed = true;
        BrakeDash(*this, 0.5f);
        Advance();
        if (sequence == 1) {
            DashDust(*this, false);
            if (input.vertical < 0) {
                if (input.horizontal * direction > 0) {
                    SetAction(212);
                    return;
                } else {
                    SetAction(211);
                    return;
                }
            }
            ++action_data[0];
            if ((direction * input.horizontal <= 0 && action_data[0] > 20) ||
                action_data[0] > 45) {
                SetAction(204);
                return;
            }
        }
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(18.5f);
            CreateEffect(125, position.x + 80 * direction, position.y + 110, direction, 1);
            CreateEffect(126, position.x, position.y + 80, direction, 1);
            PlayCommonSound(31);
        }
        return;

    case 201:
        if (!sequence || sequence == 3) {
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
            BrakeBackDash(*this);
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
            SetAction(0);
            Stop();
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-18.5f);
            speed.y = 4;
            gravity.y = 0.25f;
            BackDashBurst(*this, 80);
        }
        return;

    case 202:
        BrakeDash(*this, 0.35f);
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
            action_data[0] = 0;
            SetHorizontalSpeed(18.5f);
            speed.y = 6;
            gravity.y = 0.5f;
            DashBurst(*this, 80, 110);
        }
        if (sequence == 2 && EnteredFrame(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;

    case 203:
        speed.y -= gravity.y;
        BrakeBackDash(*this);
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(10);
            return;
        }
        if (sequence < 3) {
            DashDust(*this, true);
        }
        Advance();
        if (!sequence && EnteredFrame(*this, 4)) {
            SetHorizontalSpeed(-18.5f);
            speed.y = 6;
            gravity.y = 0.5f;
            BackDashBurst(*this, 120);
        }
        if (sequence == 2 && EnteredFrame(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;

    case 204:
        CheckLedge();
        BrakeSlide(*this, 0.5f);
        if (Advance()) {
            SetAction(0);
            preserve_speed = false;
        }
        return;

    case 208:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 0, 17.5f, 0.4f);
        return;

    case 209:
    case 212:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 10, 16, 0.5f);
        return;

    case 210:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, -10, 16, 0.5f);
        return;

    case 211:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 3, 17.5f, 0.4f);
        return;

    case 214:
        if (!AdvanceFlight(*this)) {
            return;
        }
        ReadDirection(*this);
        if (sequence == 5 || sequence == 6) {
            speed.y -= gravity.y;
        }
        if (sequence > 0 && sequence < 5) {
            Steer(*this, 0.5f, 1.5f);
            action_values[0] += 0.3f;
            if (action_values[0] > 12.0f) {
                action_values[0] = 12.0f;
            }
            if (weather == kFreeGuardEscape) {
                SpendSpirit(5, 1);
            } else {
                SpendSpirit(10, 1);
            }
            OrientSprite(*this);
            if (CanRecover(*this, 10)) {
                BeginRecovery(*this);
                return;
            }
        }
        LandFlight(*this);
        return;

    case 215:
        CheckLedge();
        if (speed.x > 0) {
            speed.x -= 0.75;
            if (speed.x < 0) {
                speed.x = 0;
            }
        }
        if (speed.x < 0) {
            speed.x += 0.75;
            if (speed.x > 0) {
                speed.x = 0;
            }
        }
        AdvanceOrIdle(*this);
        return;

    case 216:
        if (!AdvanceFlight(*this)) {
            return;
        }
        action_data[1] = static_cast<short>(
            Atan2(opponent->position.y + 100.0 - position.y,
                  (opponent->position.x - position.x) * direction));
        if (sequence == 5 || sequence == 6) {
            speed.y -= gravity.y;
        }
        if (sequence > 0 && sequence < 5) {
            Steer(*this, 0.5f, 1.5f);
            action_values[0] += 0.3f;
            if (action_values[0] > 12.0f) {
                action_values[0] = 12.0f;
            }
            if (weather == kFreeGuardEscape) {
                SpendSpirit(5, 1);
            } else {
                SpendSpirit(10, 1);
            }
            OrientSprite(*this);
            if (CanRecover(*this, 10)) {
                BeginRecovery(*this);
                return;
            }
        }
        LandFlight(*this);
        return;

    case 217:
        if (!AdvanceFlight(*this)) {
            return;
        }
        action_data[1] = static_cast<short>(
            Atan2(opponent->position.y + 100.0 - position.y,
                  (opponent->position.x - position.x) * direction));
        if (sequence == 5 || sequence == 6) {
            speed.y -= gravity.y;
        }
        if (sequence > 0 && sequence < 5) {
            Steer(*this, 0.25f, 1.5f);
            action_values[0] += 0.3f;
            if (action_values[0] > 14.5) {
                action_values[0] = 14.5f;
            }
            if (weather == kFreeGuardEscape) {
                SpendSpirit(10, 1);
            } else {
                SpendSpirit(15, 60);
            }
            OrientSprite(*this);
            if (CanRecover(*this, 20)) {
                BeginRecovery(*this);
                return;
            }
        }
        LandFlight(*this);
        return;

    case 220:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 0, 22.5f, 0.85f);
        return;

    case 221:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 10.0f, 18.0f, 0.85f);
        return;

    case 222:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, -10.0f, 18.0f, 0.85f);
        return;

    case 223:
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
                SetAction(204);
            }
        }
        return;

    case 224:
        if (!sequence || sequence == 3) {
            CheckLedge();
        }
        if (sequence == 3) {
            speed.x += 2.0;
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
            SetAction(0);
            speed.x = 0;
            gravity.y = 0;
            return;
        }
        if (EnteredSequence(*this, 1) && !action_data[0]) {
            action_data[0] = 1;
            SetHorizontalSpeed(-14.0f);
            speed.y = 4.0f;
            gravity.y = 0.5f;
            BackDashBurst(*this, 80);
        }
        return;

    case 225:
        if (sequence >= 1) {
            speed.y -= gravity.y;
        }
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(10);
            return;
        }
        if (sequence >= 2) {
            DashDust(*this, true);
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-11.0f);
            speed.y = 4.0f;
            gravity.y = 0.5f;
            BackDashBurst(*this, 120);
        }
        return;

    case 226:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(10);
            return;
        }
        if (sequence == 1) {
            DashDust(*this, false);
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            action_data[0] = 0;
            SetHorizontalSpeed(11.0f);
            speed.y = 4.0f;
            gravity.y = 0.5f;
            DashBurst(*this, 80, 110);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;

    case 300:
    case 330:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (preserve_speed) {
            BrakeSlide(*this, 0.5f);
        }
        if (speed.x > 0 && frame >= 2) {
            BrakeForward(*this, 0.75f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 2)) {
            speed.x = 10;
            PlayCommonSound(28);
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
        if (!input.buttons[0]) {
            charging = 0;
        }
        if (frame > 4) {
            BrakeForward(*this, 1.5f);
        }
        if (Advance()) {
            SetAction(0);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(0);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 2)) {
                if (charging == 1) {
                    NextSequence();
                    CreateEffect(62, position.x - 55 * direction, position.y + 97, direction, 1);
                    return;
                }
                speed.x = 15;
            }
            if (EnteredFrame(*this, 4)) {
                speed.x = 10;
                PlayCharacterSound(10);
                preserve_speed = false;
            }
            if (frame > 3) {
                BrakeForward(*this, 0.5f);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                speed.x = 17.5f;
            }
            if (EnteredFrame(*this, 3)) {
                speed.x = 10;
                PlayCommonSound(29);
                preserve_speed = false;
            }
            if (frame > 2) {
                BrakeForward(*this, 0.5f);
            }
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
        if (Advance()) {
            SetAction(0);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(0);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 3)) {
                if (charging == 1) {
                    NextSequence();
                    CreateEffect(62, position.x + 42 * direction, position.y + 84, direction, 1);
                    return;
                }
                speed.x = 15;
            }
            if (EnteredFrame(*this, 4)) {
                PlayCharacterSound(11);
                CreateEffect(58, position.x + 57 * direction, position.y, direction, -1);
                ShakeCamera(4);
                preserve_speed = false;
                speed.x = 0;
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                speed.x = 15;
            }
            if (EnteredFrame(*this, 2)) {
                PlayCharacterSound(11);
                CreateEffect(58, position.x + 57 * direction, position.y, direction, -1);
                ShakeCamera(8);
                preserve_speed = false;
                speed.x = 0;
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
            SetAction(2);
        }
        if (EnteredFrame(*this, 2)) {
            PlayCommonSound(28);
        }
        return;

    case 304:
        if (InterruptGroundAttack(*this, false)) {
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
            SetAction(0);
            return;
        }
        if (!sequence && EnteredFrame(*this, 3)) {
            if (charging == 1) {
                NextSequence();
                CreateEffect(62, position.x, position.y + 95, direction, 1);
                return;
            }
            speed.x = 8;
            PlayCommonSound(29);
        }
        if (sequence == 1 && EnteredFrame(*this, 1)) {
            speed.x = 8;
            PlayCommonSound(29);
        }
        return;

    case 305:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame >= 4) {
            BrakeForward(*this, 1.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 4)) {
            PlayCommonSound(29);
        }
        return;

    case 306:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredFrame(*this, 3)) {
            PlayCharacterSound(10);
            float args[] = {0, 0, 1};
            Spawn(848, position.x, position.y, direction, 1, args, 3);
        }
        return;

    case 307:
        if (sequence == 1) {
            speed.x -= 0.5f;
            if (speed.x < 12.5f) {
                speed.x = 12.5f;
            }
        }
        if (sequence < 3) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(3);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (!sequence && EnteredFrame(*this, 2)) {
            Stop();
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(9);
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = 20;
            speed.y = 0;
            PlayCharacterSound(12);
            float args[] = {0, 0, 3};
            Spawn(848, position.x, position.y, direction, 1, args, 3);
        }
        if (EnteredSequence(*this, 2)) {
            speed.x *= 0.5f;
            gravity.y = 0.5f;
        }
        return;

    case 308:
        if (!input.buttons[0]) {
            charging = 0;
        }
        if (sequence == 2 || sequence == 6) {
            speed.y -= gravity.y;
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            PlayCommonSound(29);
        }
        if (EnteredSequence(*this, 2)) {
            gravity.y = 0.5f;
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(9);
            return;
        }
        if (EnteredSequence(*this, 4)) {
            PlayCharacterSound(10);
        }
        if (EnteredSequence(*this, 5)) {
            float args[] = {0, 0, 4};
            Spawn(848, position.x, position.y, direction, 1, args, 3);
            ShakeCamera(5);
            PlayCharacterSound(10);
            speed.x = -4;
            speed.y = 10;
            gravity.y = 0.75f;
        }
        if (!sequence && EnteredFrame(*this, 3) && charging == 1) {
            CreateEffect(62, position.x - 79 * direction, position.y + 178, direction, 1);
            SetSequence(3);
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
            speed.y = 12.5f;
            gravity.y = 0.6f;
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
                SetAction(2);
            } else {
                SetAction(3);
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
        if (frame >= 4) {
            BrakeForward(*this, 0.75f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 2)) {
            speed.x = 10;
            preserve_speed = false;
        }
        if (EnteredFrame(*this, 3)) {
            PlayCharacterSound(10);
        }
        return;

    case 321:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame > 3) {
            BrakeForward(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            speed.x = 15;
            preserve_speed = false;
        }
        if (EnteredFrame(*this, 4)) {
            speed.x = 0;
            PlayCharacterSound(11);
            CreateEffect(58, position.x + 57 * direction, position.y, direction, -1);
            ShakeCamera(8);
        }
        return;

    case 322:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (speed.x > 0) {
            BrakeForward(*this, 2);
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(0);
            return;
        }
        if (!sequence && EnteredFrame(*this, 3)) {
            speed.x = 8;
            PlayCommonSound(29);
        }
        return;

    case 400:
        if (!BeginLightShot(*this, 400)) {
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!LightShot(*this, 400)) {
            return;
        }
        if (sequence == 1) {
            ++action_data[0];
            if ((action_data[0] > 15 && !charging) || action_data[0] >= 60) {
                NextSequence();
                return;
            }
        }
        ReleaseChargedLightShot(*this, 400);
        return;

    case 401:
        if (!BeginLightShot(*this, 401)) {
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!LightShot(*this, 401)) {
            return;
        }
        if (sequence == 1 && sequence_time > 15) {
            NextSequence();
            return;
        }
        ReleaseChargedLightShot(*this, 401);
        return;

    case 402:
        if (!BeginLightShot(*this, 402)) {
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kCrouching);
            return;
        }
        if (!LightShot(*this, 402)) {
            return;
        }
        if (sequence == 1) {
            ++action_data[0];
            if ((action_data[0] > 15 && !charging) || action_data[0] >= 60) {
                NextSequence();
                return;
            }
        }
        ReleaseChargedLightShot(*this, 402);
        return;

    case 404:
        if (!BeginLightShot(*this, 404)) {
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
            return;
        }
        if (!LightShot(*this, 404)) {
            return;
        }
        if (sequence == 1) {
            ++action_data[0];
            if ((action_data[0] > 15 && !charging) || action_data[0] >= 60) {
                NextSequence();
                return;
            }
        }
        ReleaseChargedLightShot(*this, 404);
        return;

    case 405:
        if (!BeginLightShot(*this, 405)) {
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
            return;
        }
        if (!LightShot(*this, 405)) {
            return;
        }
        if (sequence == 1 && sequence_time > 15) {
            NextSequence();
            return;
        }
        ReleaseChargedLightShot(*this, 405);
        return;

    case 406:
        if (!BeginLightShot(*this, 406)) {
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
            return;
        }
        if (!LightShot(*this, 406)) {
            return;
        }
        if (sequence == 1 && sequence_time > 15) {
            NextSequence();
            return;
        }
        ReleaseChargedLightShot(*this, 406);
        return;

    case 408:
        if (!sequence || sequence == 3) {
            CheckLedge();
        }
        if (!sequence) {
            BrakeForward(*this, 0.5f);
        }
        if (sequence == 1 || sequence == 2) {
            speed.y -= gravity.y;
            speed.x += 0.75f;
            if (speed.x >= -3) {
                speed.x = -3;
            }
            if (IsLanding()) {
                SetSequence(3);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (sequence == 1) {
            if (EnteredFrame(*this, 0)) {
                speed.x = -17.5f;
                speed.y = 6;
                gravity.y = 0.3f;
            }
            if (EnteredFrame(*this, 1)) {
                PlayCharacterSound(10);
                float args[] = {0, 0, 1};
                Spawn(848, position.x, position.y, direction, 1, args, 3);
            }
        }
        return;

    case 409:
        speed.y -= gravity.y;
        if (IsLanding()) {
            SetAction(10);
            Stop();
            position.y = GroundHeight();
            return;
        }
        AdvanceOrFall(*this);
        return;

    case 410:
        HeavyShot(*this, false);
        return;

    case 411:
        BeamShot(*this, 411);
        return;

    case 412:
        BeamShot(*this, 412);
        return;

    case 414:
        HeavyShot(*this, true);
        return;

    case 415:
        BeamShot(*this, 415);
        return;

    case 416:
        BeamShot(*this, 416);
        return;

    case 418:
        if (!sequence || sequence == 3) {
            CheckLedge();
        }
        if (!sequence) {
            BrakeForward(*this, 0.75f);
        }
        if (sequence == 1 || sequence == 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(3);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (sequence == 1) {
            if (EnteredFrame(*this, 0)) {
                PlayCommonSound(29);
                speed.x = 12.5f;
                speed.y = 15;
                gravity.y = 0.5f;
            }
            if (EnteredFrame(*this, 6)) {
                PlayCommonSound(29);
                collision = kNoContact;
                collision_limit = 1;
            }
        }
        return;

    case 500:
        TwinOrbs(*this, false);
        if (sequence == 1 && sequence_time >= 20) {
            NextSequence();
            return;
        }
        if (sequence == 3 && EnteredFrame(*this, 0)) {
            SetAction(Character::kIdle);
        }
        return;

    case 501:
        TwinOrbs(*this, true);
        if (sequence == 1 && sequence_time >= 20) {
            NextSequence();
            return;
        }
        if (sequence == 3 && EnteredFrame(*this, 0)) {
            SetAction(Character::kIdle);
        }
        return;

    case 505:
        if (RushLanding(*this)) {
            position.y = GroundHeight();
            Stop();
            SetAction(kLand);
            return;
        }
        if (sequence == 1) {
            speed.x += 1.5f;
            if (collision != kNoContact) {
                action_data[1] = 1;
            }
            if (WallDirection() * direction < 0) {
                collision = kNoContact;
                strike_immunity = 2;
                projectile_immunity = 2;
                if (position.x > 2080 || position.x < -800) {
                    speed.x = -17.5f;
                    speed.y = 2;
                    NextSequence();
                    action_data[0] = 0;
                }
                return;
            }
        }
        if (sequence == 2) {
            if (WallDirection() * direction < 0) {
                collision = AttackObject::kNoContact;
                strike_immunity = 2;
                projectile_immunity = 2;
                clamp_horizontal = false;
            } else {
                clamp_horizontal = true;
                BrakeRush(*this, false);
                ++action_data[0];
                if (action_data[0] >= 10) {
                    NextSequence();
                    return;
                }
                if (action_data[1]) {
                    collision = kHitContact;
                }
            }
        }
        FinishWallRush(*this, false);
        return;

    case 506:
        if (RushLanding(*this)) {
            position.y = GroundHeight();
            Stop();
            SetAction(kLand);
            return;
        }
        if (sequence == 1) {
            speed.x += 3.0f;
            if (collision != kNoContact) {
                action_data[1] = 1;
            }
            if (WallDirection() * direction < 0) {
                collision = kNoContact;
                strike_immunity = 2;
                projectile_immunity = 2;
                if (position.x > 2080 || position.x < -800) {
                    speed.x = -17.5f;
                    speed.y = 2;
                    NextSequence();
                    action_data[0] = 0;
                    if (position.y < 160) {
                        position.y = 160;
                    }
                }
                return;
            }
        }
        if (sequence == 2) {
            if (WallDirection() * direction < 0) {
                collision = AttackObject::kNoContact;
                strike_immunity = 2;
                projectile_immunity = 2;
            } else {
                clamp_horizontal = true;
                BrakeRush(*this, false);
                ++action_data[0];
                if (action_data[0] >= 10) {
                    NextSequence();
                    return;
                }
                if (action_data[1]) {
                    collision = kHitContact;
                }
            }
        }
        FinishWallRush(*this, false);
        return;

    case 507:
        if (!BeginAirWallRush(*this)) {
            return;
        }
        if (sequence == 1) {
            speed.x += 1.5f;
            if (WallDirection() * direction < 0) {
                collision = kNoContact;
                ++action_data[0];
                strike_immunity = 2;
                projectile_immunity = 2;
                if (action_data[0] >= 30) {
                    speed.x = -12.5f;
                    speed.y = 2;
                    gravity.y = 0.5f;
                    NextSequence();
                    action_data[0] = 0;
                }
                return;
            }
        }
        if (sequence == 2) {
            if (WallDirection() * direction < 0) {
                collision = AttackObject::kNoContact;
                strike_immunity = 2;
                projectile_immunity = 2;
            } else {
                clamp_horizontal = true;
                BrakeRush(*this, true);
                ++action_data[0];
                if (action_data[0] >= 10) {
                    NextSequence();
                    return;
                }
            }
        }
        FinishWallRush(*this, true);
        return;

    case 508:
        if (!BeginAirWallRush(*this)) {
            return;
        }
        if (sequence == 1) {
            speed.x += 1.5f;
            if (WallDirection() * direction < 0) {
                collision = kNoContact;
                ++action_data[0];
                strike_immunity = 2;
                projectile_immunity = 2;
                if (action_data[0] >= 30) {
                    speed.x = -12.5f;
                    speed.y = 2;
                    gravity.y = 0.5f;
                    NextSequence();
                    action_data[0] = 0;
                }
                return;
            }
        }
        if (sequence == 2) {
            if (WallDirection() * direction < 0) {
                collision = AttackObject::kNoContact;
                strike_immunity = 2;
                projectile_immunity = 2;
            } else {
                clamp_horizontal = true;
                BrakeRush(*this, true);
                ++action_data[0];
                if (action_data[0] >= 10) {
                    NextSequence();
                    return;
                }
            }
        }
        FinishWallRush(*this, true);
        return;

    case 510:
        Throw(*this);
        return;

    case 520:
        CheckLedge();
        BeginPillar(*this, 1);
        if (EnteredSequence(*this, 4)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence && EnteredFrame(*this, 5) && charging) {
            CreateEffect(62, position.x - 6 * direction,
                         position.y + 300, direction, 1);
            SetSequence(4);
            return;
        }
        FinishPillar(*this, false);
        return;

    case 521:
        CheckLedge();
        BeginPillar(*this, 2);
        if (EnteredSequence(*this, 4)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence && EnteredFrame(*this, 5) && charging) {
            CreateEffect(62, position.x - 6 * direction,
                         position.y + 300, direction, 1);
            SetSequence(4);
            return;
        }
        FinishPillar(*this, false);
        return;

    case 522:
        if (sequence == 9) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(9);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        BeginPillar(*this, 1);
        if (EnteredSequence(*this, 4)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 9)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence && EnteredFrame(*this, 5) && charging) {
            CreateEffect(62, position.x - 6 * direction,
                         position.y + 310, direction, 1);
            SetSequence(4);
            return;
        }
        FinishPillar(*this, true);
        return;

    case 523:
        if (sequence == 9) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(9);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        BeginPillar(*this, 2);
        if (EnteredSequence(*this, 4)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 9)) {
            SetAction(kFalling);
            return;
        }
        if (!sequence && EnteredFrame(*this, 5) && charging) {
            CreateEffect(62, position.x - 6 * direction,
                         position.y + 310, direction, 1);
            SetSequence(4);
            return;
        }
        FinishPillar(*this, true);
        return;

    case 525:
        Eruption(*this, false);
        return;

    case 526:
        Eruption(*this, true);
        return;

    case 530:
        RushBlast(*this, false);
        return;

    case 531:
        RushBlast(*this, true);
        return;

    case 540:
        OverheadOrb(*this, 1, false, false);
        return;

    case 541:
        OverheadOrb(*this, 2, false, false);
        return;

    case 542:
        OverheadOrb(*this, 1, true, false);
        return;

    case 543:
        OverheadOrb(*this, 2, true, false);
        return;

    case 545:
        OverheadOrb(*this, 1, false, true);
        return;

    case 546:
        OverheadOrb(*this, 2, false, true);
        return;

    case 547:
        if (sequence == 2) {
            CheckLedge();
        }
        skill_index = 2;
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                SetSequence(2);
                position.y = GroundHeight();
                return;
            }
        }
        AirEruption(*this);
        return;

    case 550:
        CheckLedge();
        Satellites(*this, false, false);
        return;

    case 551:
        CheckLedge();
        Satellites(*this, false, true);
        return;

    case 552:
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
        Satellites(*this, true, false);
        return;

    case 553:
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
        Satellites(*this, true, true);
        return;

    case 560:
        JetFlight(*this, 560);
        return;

    case 561:
        JetFlight(*this, 561);
        return;

    case 562:
        JetFlight(*this, 562);
        return;

    case 563:
        JetFlight(*this, 563);
        return;

    case 565:
        CheckLedge();
        Burst(*this, false, false);
        return;

    case 566:
        CheckLedge();
        Burst(*this, false, true);
        return;

    case 567:
        if (sequence == 3) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                SetSequence(3);
                Stop();
                return;
            }
        }
        Burst(*this, true, false);
        return;

    case 568:
        if (sequence == 3) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                SetSequence(3);
                Stop();
                return;
            }
        }
        Burst(*this, true, true);
        return;

    case 570:
        CheckLedge();
        BeginOrb(*this);
        AdvanceOrIdle(*this);
        // The original tests the sequence again at the frame trigger.
        if (!sequence) {
            if (!sequence && !frame_time && frame == 1) {
                SpawnOrb(*this, 0, 4);
            }
        }
        if (EnteredSequence(*this, 1)) {
            LaunchOrb(*this, 60);
        }
        return;

    case 571:
        CheckLedge();
        BeginOrb(*this);
        AdvanceOrIdle(*this);
        if (sequence == 1) {
            if (sequence_time == 1) {
                collision = kHitContact;
            }
            if (sequence_time >= 8) {
                NextSequence();
                return;
            }
            if (sequence_time % 10 == 1) {
                SpawnOrb(*this, 0.25f, 5);
            }
        }
        if (EnteredSequence(*this, 1)) {
            SpendSpirit(200, 120);
            GainCardGauge(30);
        }
        return;

    case 572:
        if (sequence == 4) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                SetSequence(4);
                return;
            }
        }
        BeginOrb(*this);
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (!sequence && !frame_time && frame == 1) {
                SpawnOrb(*this, 0, 4);
            }
        }
        if (EnteredSequence(*this, 1)) {
            LaunchOrb(*this, 120);
        }
        if (EnteredSequence(*this, 3)) {
            gravity.y = 0.5f;
        }
        if (EnteredSequence(*this, 4)) {
            SetAction(kFalling);
        }
        return;

    case 573:
        if (sequence == 3) {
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
        BeginOrb(*this);
        if (EnteredSequence(*this, 1)) {
            collision = kHitContact;
        }
        AdvanceOrIdle(*this);
        if (sequence == 1) {
            if (sequence_time >= 8) {
                NextSequence();
                return;
            }
            if (sequence_time % 10 == 1) {
                SpawnOrb(*this, 0.25f, 5);
            }
        }
        if (EnteredSequence(*this, 1)) {
            SpendSpirit(200, 120);
            GainCardGauge(30);
        }
        if (sequence == 2 && EnteredFrame(*this, 3)) {
            gravity.y = 0.5f;
        }
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
        }
        return;

    case 599:
        GroundWave(*this);
        return;

    case 600:
        CheckLedge();
        Spell600(*this, false);
        return;

    case 650:
        if (sequence == 3) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(3);
                Stop();
                position.y = GroundHeight();
                return;
            }
        }
        Spell600(*this, true);
        return;

    case 601:
        Spell601(*this);
        return;

    case 602:
        Spell602(*this);
        return;

    case 603:
        CheckLedge();
        SetSpellBackground(0, 2);
        Spell603(*this, false);
        return;

    case 653:
        SetSpellBackground(0, 2);
        if (sequence == 4) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                SetSequence(4);
                return;
            }
        }
        Spell603(*this, true);
        return;

    case 604:
        Spell604(*this);
        return;

    case 605:
        CheckLedge();
        Spell605(*this, false);
        return;

    case 655:
        if (sequence == 4) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                SetSequence(4);
                return;
            }
        }
        Spell605(*this, true);
        return;

    case 606:
        Spell606(*this);
        return;

    case 607:
        Spell607(*this);
        return;

    case 608:
        Spell608(*this);
        return;

    case 609:
        Spell609(*this, false);
        return;

    case 658:
        Spell658(*this);
        return;

    case 659:
        Spell609(*this, true);
        return;

    case 610:
        Spell610(*this);
        return;

    case 611:
        Spell611(*this, false);
        return;

    case 612:
        Spell612(*this, false);
        return;

    case 662:
        Spell612(*this, true);
        return;

    case 613:
        Spell613(*this);
        return;

    case 614:
        Spell614(*this);
        return;

    case 616:
        Spell611(*this, true);
        return;

    case 695:
        SystemCard(*this, 4);
        return;

    case 696:
        Spell696(*this);
        return;

    case 707:
        Story707(*this);
        return;

    case 708:
        Story708(*this);
        return;

    case 710:
        Story710(*this);
        return;

    case 720:
        Story720(*this);
        return;

    case 730:
        Story730(*this);
        return;

    case 731:
        Story731(*this);
        return;

    case 732:
        Story732(*this);
        return;

    case 740:
        Story740(*this);
        return;

    case 770:
        Story770(*this);
        return;

    case 780:
        Story780(*this);
        return;

    case 788:
        Story788(*this);
        return;

    case 791:
        Story791(*this);
        return;

    case 795:
        Story795(*this);
        return;

    case 797:
        Story797(*this, false);
        return;

    case 798:
        Story797(*this, true);
        return;

    default:
        UpdateCommonAction();
        return;
    }
    Advance();
}

#pragma inline_depth()
