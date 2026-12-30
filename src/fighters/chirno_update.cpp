#include "fighters/chirno.h"

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/chirno_shots.h"
#include "fighters/chirno_skills.h"
#include "fighters/chirno_spells.h"
#include "fighters/chirno_story.h"
#include "fighters/flight_update.h"
#include "fighters/story_update.h"

using namespace action_update;
using namespace chirno_update;
using namespace flight_update;

void Chirno::Update() {
    center_x = 0;
    center_y = 100;

    if (control_mode == kStoryOpponent) {
        if (cards >= 1) {
            switch (hand[0].id) {
            case 0:
            case 1:
            case 2:
            case 3:
                guard_lock = 2;
                defense_scale = 0.25f;
                damage_accumulation_scale = 2.0f;
                stagger_scale = 0;
                story_armor_icon = 1;
                if (attack_frame->unknown_a0[2] == 1) {
                    story_armor_icon = 3;
                    damage_accumulation_scale = 3.5f;
                }
                if (attack_frame->unknown_a0[2] == 2) {
                    story_armor_icon = 3;
                    damage_accumulation_scale = 5.0f;
                }
                break;
            case 4:
            case 5:
            case 6:
            case 7:
                guard_lock = 2;
                defense_scale = 0.25f;
                damage_accumulation_scale = 1.0f;
                stagger_scale = 0;
                story_armor_icon = 1;
                if (attack_frame->unknown_a0[2] == 1) {
                    story_armor_icon = 3;
                    damage_accumulation_scale = 6.0f;
                }
                if (attack_frame->unknown_a0[2] == 2) {
                    story_armor_icon = 3;
                    damage_accumulation_scale = 6.0f;
                }
                break;
            }
        }
        if (story_armor_state == 1) {
            if (accumulated_damage >= max_hp && !knocked_out) {
                story_armor_icon = 2;
                story_armor_state = 2;
                TurnKeepingSpeed();
                SetAction(149);
                CreateEffect(53, position.x, position.y + 100, direction, 1);
                if (cards >= 1) {
                    switch (hand[0].id) {
                    case 0:
                    case 1:
                    case 2:
                    case 3:
                        break_time = 300;
                        break_duration = 300;
                        break;
                    case 4:
                    case 5:
                    case 6:
                    case 7:
                        break_time = 300;
                        break_duration = 300;
                        break;
                    }
                }
            }
            if (hp <= 0) {
                story_armor_state = 2;
            }
        }
        if (break_time > 0) {
            if (limit > 0 && limit < 100) {
                limit = 0;
            }
            if (break_time != 1 && hp > 0) {
                story_armor_icon = 2;
                guard_lock = 2;
                stagger_scale = 1.0f;
                defense_scale = 1.0f;
                --break_time;
                recovery_delay = 6000;
            } else {
                guard_lock = 0;
                break_time = 0;
                recovery_delay = 0;
                accumulated_damage = 0;
                counters[4] = 0;
                counters[story::kStep] = 1;
                counters[1] = 0;
                counters[story::kTimer] = 0;
                counters[0] = 0;
                story_armor_state = 1;
            }
        }
        if (hp <= 0) {
            story_armor_icon = 0;
        }
    }

    if (effect_timer > 0) {
        --effect_timer;
        card_gain_scale = 0;
        if (action >= 600 && action <= 689 && action != 610 && action != 660) {
            effect_timer = 0;
        }
        if ((action == 610 || action == 660) && !sequence && !frame) {
            effect_timer = 0;
        }
        if (hp <= 0 || opponent->hp <= 0) {
            effect_timer = 0;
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
            SetAction(kIdle);
        }
        return;

    case 4:
        CheckLedge();
        SetHorizontalSpeed(6.5f);
        break;

    case 5:
        CheckLedge();
        SetHorizontalSpeed(-6.5f);
        break;

    case 6:
        if (!sequence) {
            CheckLedge();
            if (!sequence && !preserve_speed) {
                Stop();
            }
        }
        if (sequence > 0) {
            speed.y -= gravity.y;
            ControlDescent();
            if (IsLanding()) {
                Land(*this);
                return;
            }
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(0);
            speed.y = 16.0f;
            gravity.y = 0.75f;
            preserve_speed = false;
        }
        return;

    case 7:
        if (!sequence) {
            CheckLedge();
            if (!sequence && !preserve_speed) {
                Stop();
            }
        }
        if (sequence > 0) {
            speed.y -= gravity.y;
            ControlDescent();
            if (IsLanding()) {
                Land(*this);
                return;
            }
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(5.0f);
            speed.y = 16.0f;
            gravity.y = 0.75f;
            preserve_speed = false;
        }
        return;

    case 8:
        if (!sequence) {
            CheckLedge();
            if (!sequence && !preserve_speed) {
                Stop();
            }
        }
        if (sequence > 0) {
            speed.y -= gravity.y;
            ControlDescent();
            if (IsLanding()) {
                Land(*this);
                return;
            }
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-5.0f);
            speed.y = 16.0f;
            gravity.y = 0.75f;
            preserve_speed = false;
        }
        return;

    case 9:
    case 11:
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
                SetAction(kIdle);
            } else {
                SetAction(2);
            }
        }
        return;

    case 197:
        if (sequence == 0 || sequence == 3) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(3);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        if (FinishWakeup(*this)) {
            return;
        }
        if (sequence == 3 && frame == 2 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = 15.5f;
            speed.y = 6.0f;
            gravity.y = 0.4f;
        }
        return;

    case 198:
        if (sequence == 0 || sequence == 3) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(3);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        if (FinishWakeup(*this)) {
            return;
        }
        if (sequence == 3 && frame == 2 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = -15.5f;
            speed.y = 6.0f;
            gravity.y = 0.4f;
        }
        return;

    case 199:
        CheckLedge();
        if (FinishWakeup(*this)) {
            return;
        }
        if (!sequence && frame == 8 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        return;

    case 200:
        CheckLedge();
        preserve_speed = true;
        Advance();
        if (sequence == 1) {
            DashDust(*this, false);
            if (input.vertical < 0) {
                if (input.horizontal * direction > 0) {
                    SetAction(212);
                } else {
                    SetAction(211);
                }
                return;
            }
            ++action_data[0];
            if ((direction * input.horizontal <= 0 && action_data[0] > 5) ||
                action_data[0] > 60) {
                SetAction(204);
                return;
            }
        }
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(11.5f);
            DashBurst(*this, 80, 80);
        }
        return;

    case 201:
        if (!sequence || sequence == 3) {
            CheckLedge();
        }
        if (sequence == 3) {
            speed.x += 0.75;
            if (speed.x > 0) {
                speed.x = 0;
            }
        }
        if (!IsGrounded()) {
            DashDust(*this, true);
        }
        if (sequence == 2 && sequence_time >= 12) {
            NextSequence();
            return;
        }
        if (Advance()) {
            SetAction(kIdle);
            Stop();
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-11.5f);
            BackDashBurst(*this, 80);
        }
        return;

    case 202:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(10);
            return;
        }
        if (sequence == 1 || sequence == 2) {
            DashDust(*this, false);
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(11.5f);
            speed.y = 4.0f;
            gravity.y = 0.5f;
            DashBurst(*this, 80, 110);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;

    case 203:
        speed.y -= gravity.y;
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
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-11.5f);
            speed.y = 4.0f;
            gravity.y = 0.5f;
            BackDashBurst(*this, 120);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;

    case 204:
        CheckLedge();
        BrakeSlide(*this, 0.5f);
        if (Advance()) {
            SetAction(kIdle);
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
        if (IsGrounded() || speed.y > 0) {
            graze_time = 2;
        }
        if (sequence > 0) {
            ControlDescent();
            speed.y -= gravity.y;
            if (speed.y < -20.0f) {
                speed.y = -20.0f;
            }
        }
        if (sequence == 1 && speed.y < 4.0f) {
            SetSequence(2);
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(0);
            speed.y = 22.5f;
            gravity.y = 0.85f;
            preserve_speed = false;
            CreateEffect(63, position.x, position.y, direction, 1);
        }
        return;

    case 209:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        if (IsGrounded() || speed.y > 0) {
            graze_time = 2;
        }
        if (sequence > 0) {
            ControlDescent();
            speed.y -= gravity.y;
            if (speed.y < -20.0f) {
                speed.y = -20.0f;
            }
        }
        if (sequence == 1 && speed.y < 4.0f) {
            SetSequence(2);
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(10.0f);
            speed.y = 18.0f;
            gravity.y = 0.85f;
            preserve_speed = false;
            CreateEffect(63, position.x, position.y, direction, 1);
        }
        return;

    case 210:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        if (IsGrounded() || speed.y > 0) {
            graze_time = 2;
        }
        if (sequence > 0) {
            ControlDescent();
            speed.y -= gravity.y;
            if (speed.y < -20.0f) {
                speed.y = -20.0f;
            }
        }
        if (sequence == 1 && speed.y < 4.0f) {
            SetSequence(2);
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-10.0f);
            speed.y = 18.0f;
            gravity.y = 0.85f;
            preserve_speed = false;
            CreateEffect(63, position.x, position.y, direction, 1);
        }
        return;

    case 211:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 3.0f, 22.5f, 0.85f);
        return;

    case 212:
        if (!sequence) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 10.0f, 16.0f, 0.7f);
        return;

    case 214:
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
        action_data[1] = static_cast<short>(
            Atan2(opponent->position.y + 100.0 - position.y,
                  (opponent->position.x - position.x) * direction));
        if (sequence == 5 || sequence == 6) {
            speed.y -= gravity.y;
        }
        if (sequence > 0 && sequence < 5) {
            Steer(*this, 0.25f, 0.75f);
            action_values[0] += 0.3f;
            if (action_values[0] > 12.0f) {
                action_values[0] = 12.0f;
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
            SetAction(kIdle);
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
        AdvanceOrIdle(*this);
        if (!frame_time && frame == 3) {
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
        if (frame > 3) {
            BrakeSlide(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (!frame_time && frame == 3) {
            speed.x = 5.0f;
            PlayCharacterSound(51);
        }
        if (!frame_time && frame == 5) {
            float params[3] = {0, 0, 4.0f};
            Spawn(848, position.x + direction * attack_frame->effect_x,
                  position.y - attack_frame->effect_y, direction, 1, params, 3);
        }
        if (!frame_time && frame == 6) {
            collision = kNoContact;
        }
        if (!frame_time && frame == 7) {
            collision = kNoContact;
        }
        return;

    case 302:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (!input.buttons[0]) {
            charging = 0;
        }
        if (speed.x > 0) {
            BrakeForward(*this, 0.75f);
        }
        if (Advance()) {
            SetAction(kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kIdle);
            return;
        }
        if (!sequence) {
            if (!frame_time && frame == 4 && charging) {
                CreateEffect(62, position.x, position.y + 205, direction, 1);
                NextSequence();
                return;
            }
            if (!frame_time && frame == 6) {
                speed.x = 12.5f;
                PlayCharacterSound(52);
                float params[3] = {0, 0, 0};
                Spawn(990, position.x + direction * attack_frame->effect_x,
                      position.y - attack_frame->effect_y, direction, 1, params, 3);
            }
        }
        if (sequence == 1 && !frame_time && frame == 7) {
            speed.x = 15.0f;
            PlayCharacterSound(52);
            float params[3] = {0, 0, 0};
            Spawn(990, position.x + direction * attack_frame->effect_x,
                  position.y - attack_frame->effect_y, direction, 1, params, 3);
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
        if (!frame_time && frame == 2) {
            PlayCommonSound(27);
        }
        return;

    case 304:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame >= 9 && speed.x > 0) {
            speed.x -= 1.0;
            if (speed.x < 0) {
                speed.x = 0;
            }
        }
        if (!input.buttons[0]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (!sequence) {
            if (!frame_time && frame == 3) {
                float params[3] = {0, 0, 7.0f};
                Spawn(848, position.x + direction * attack_frame->effect_x,
                      position.y - attack_frame->effect_y, direction, 1, params, 3);
            }
            if (!frame_time && frame == 5) {
                speed.x = 13.0f;
                PlayCommonSound(29);
            }
        }
        return;

    case 305:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame >= 4) {
            BrakeForward(*this, 1.0f);
        }
        AdvanceOrIdle(*this);
        if (!frame_time && frame == 4) {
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
        if (!frame_time && frame == 3) {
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
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (!frame_time && frame == 6) {
            PlayCharacterSound(52);
            float params[3] = {0, 0, 0};
            Spawn(990, position.x + direction * attack_frame->effect_x,
                  position.y - attack_frame->effect_y, direction, 1, params, 3);
        }
        if (!frame_time && frame == 13) {
            gravity.y = 0.5f;
        }
        return;

    case 308:
        if (!input.buttons[0]) {
            charging = 0;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (sequence == 1) {
            if (!frame_time && !frame) {
                speed.x *= 0.2f;
                speed.y *= 0.2f;
                gravity.y = 0.1f;
                PlayCharacterSound(50);
            }
            if (collision != kNoContact) {
                ++action_data[0];
                if (action_data[0] >= 3 && collision_limit > 0) {
                    action_data[0] = 0;
                    collision = kNoContact;
                }
            }
            if (sequence_time % 2 == 0) {
                float params[3] = {0, 0, 6.0f};
                Spawn(848, position.x + (90.0 - static_cast<float>(RandomRange(100))) * direction,
                      position.y + 20.0 + static_cast<float>(RandomRange(100)), direction, 1, params, 3);
            }
        }
        if (sequence == 2 && !frame_time && !frame) {
            gravity.y = 0.5f;
        }
        return;

    case 309:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (sequence == 1 && !frame_time && !frame) {
            PlayCommonSound(29);
            speed.x = 7.0f;
            speed.y = 18.5f;
            gravity.y = 0.1f;
        }
        if (sequence == 2 && !frame_time && !frame) {
            speed.x *= 0.5f;
            speed.y *= 0.25f;
            gravity.y = 0.5f;
        }
        return;

    case 310:
        if (sequence == 2) {
            BrakeForward(*this, 1.0f);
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
        if (!sequence && !frame_time && frame == 7) {
            PlayCommonSound(29);
        }
        return;

    case 320:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (frame > 1) {
            BrakeForward(*this, 2.0f);
        }
        AdvanceOrIdle(*this);
        if (!frame_time && frame == 2) {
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
        if (!frame_time && frame == 3) {
            PlayCharacterSound(51);
            speed.x = 7.5f;
            preserve_speed = false;
        }
        if (!frame_time && frame == 5) {
            float params[3] = {0, 0, 4.0f};
            Spawn(848, position.x + direction * attack_frame->effect_x,
                  position.y - attack_frame->effect_y, direction, 1, params, 3);
        }
        if (!frame_time && frame == 6) {
            collision = kNoContact;
        }
        if (!frame_time && frame == 7) {
            collision = kNoContact;
        }
        return;

    case 322:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame > 5) {
            BrakeForward(*this, 3.0f);
        }
        AdvanceOrIdle(*this);
        if (!frame_time && frame == 4) {
            speed.x = 15.0f;
            PlayCharacterSound(52);
            float params[3] = {0, 0, 0};
            Spawn(990, position.x + direction * attack_frame->effect_x,
                  position.y - attack_frame->effect_y, direction, 1, params, 3);
        }
        return;

    case 400:
        Shot400(*this);
        return;
    case 401:
        Shot401(*this);
        return;
    case 402:
        Shot402(*this);
        return;
    case 404:
        Shot404(*this);
        return;
    case 405:
        Shot405(*this);
        return;
    case 406:
        Shot406(*this);
        return;
    case 408:
        Shot408(*this);
        return;
    case 409:
        Shot409(*this);
        return;
    case 410:
        Shot410(*this);
        return;
    case 411:
        Shot411(*this);
        return;
    case 412:
        Shot412(*this);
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
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        Shot414Body(*this);
        return;
    case 415:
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
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (EnteredSequence(*this, 2)) {
            SetAction(kFalling);
            return;
        }
        if (sequence == 0) {
            if (!frame_time && frame == 3) {
                GainCardGauge(50);
                PlayCharacterSound(2);
                collision = kHitContact;
                SpendSpirit(200, 60);
                float params[3] = {0, 40.0f, 0};
                Spawn(806, position.x + 68 * direction, position.y + 108, direction, 1, params, 3);
                for (float i = 0; i < 12; ++i) {
                    params[0] = i * 30.0;
                    params[1] = Sin(-params[0]) * 20.0 + 7.0;
                    params[2] = 4.0f;
                    Spawn(806, position.x + 68 * direction, position.y + 108, direction, 1, params,
                          3);
                }
            }
            if (!frame_time && frame == 13) {
                gravity.y = 0.5f;
            }
        }
        return;
    case 416:
        if (!input.buttons[2]) {
            charging = 0;
        }
        if (sequence == 3) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                SetSequence(3);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 3)) {
            SetAction(kFalling);
            return;
        }
        if (sequence == 0 && !frame_time && frame == 1) {
            float params[3] = {0, 0, 0};
            Spawn(808, position.x + direction * attack_frame->effect_x,
                  position.y - attack_frame->effect_y, direction, 1, params, 3);
        }
        if (sequence == 1 && (!charging || sequence_time >= 40)) {
            NextSequence();
            return;
        }
        if (sequence == 2) {
            if (!frame_time && frame == 1) {
                collision = kHitContact;
                SpendSpirit(200, 60);
                GainCardGauge(50);
            }
            if (!frame_time && frame == 6) {
                gravity.y = 0.5f;
            }
        }
        return;
    case 418:
        Shot418(*this);
        return;

    // Keep the sequence changes in the dispatch. VC8 shares the exits
    // between the ground and air variants and later story actions.
    case 500:
        CheckLedge();
        AdvanceIceShot(*this, false, false);
        if (!ChargeIcicles(*this, false, false)) {
            return;
        }
        FireIcicles(*this, false);
        return;
    case 501:
        CheckLedge();
        AdvanceIceShot(*this, true, false);
        if (!ChargeIcicles(*this, true, false)) {
            return;
        }
        FireIcicles(*this, false);
        return;
    case 502:
        if (LandIceShot(*this)) {
            return;
        }
        AdvanceIceShot(*this, false, true);
        if (!ChargeIcicles(*this, false, true)) {
            return;
        }
        FireIcicles(*this, true);
        return;
    case 503:
        if (LandIceShot(*this)) {
            return;
        }
        AdvanceIceShot(*this, true, true);
        if (!ChargeIcicles(*this, true, true)) {
            return;
        }
        FireIcicles(*this, true);
        return;
    case 505:
        Skill505(*this, 12, 0.0f);
        return;
    case 506:
        Skill505(*this, 32, 120.0f);
        return;
    case 510:
        Skill510(*this);
        return;
    case 512:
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
        skill_index = 8;
        if (!input.buttons[1]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 5)) {
            SetAction(kFalling);
            return;
        }
        if (sequence == 2 && !frame_time && frame == 2) {
            PlayCharacterSound(8);
            SpendSpirit(200, 120);
            GainCardGauge(50);
            collision = kHitContact;
            float params[3] = {0, 15.0f, 0};
            Spawn(812, position.x + 86 * direction, position.y + 117, direction, 1, params, 3);
            params[0] = -30.0f;
            Spawn(812, position.x + 86 * direction, position.y + 117, direction, 1, params, 3);
            params[0] = 30.0f;
            Spawn(812, position.x + 86 * direction, position.y + 117, direction, 1, params, 3);
        }
        if (sequence == 3 && sequence_time >= 8) {
            NextSequence();
            return;
        }
        if (sequence == 4 && !frame_time && frame == 2) {
            gravity.y = 0.5f;
        }
        return;
    case 520:
        CheckIceDashInput(*this, false);
        if (sequence == 1) {
            speed.x += 0.2f;
            if (speed.x > 12.5) {
                speed.x = 12.5f;
            }
            if (action_data[0] == 1) {
                speed.x *= -0.5;
                NextSequence();
                ShakeCamera(5.0f);
                return;
            }
            if (sequence_time >= 120 || (!charging && sequence_time >= 30)) {
                SetSequence(3);
                return;
            }
        }
        AdvanceIceDash(*this, false);
        return;
    case 521:
        CheckIceDashInput(*this, true);
        if (sequence == 1) {
            speed.x += 0.05f;
            if (speed.x > 12.5) {
                speed.x = 12.5f;
            }
            if (action_data[0] == 1) {
                speed.x *= -0.5;
                NextSequence();
                ShakeCamera(5.0f);
                return;
            }
            if (sequence_time >= 120 || (!charging && sequence_time >= 30)) {
                SetSequence(3);
                return;
            }
        }
        AdvanceIceDash(*this, true);
        return;
    case 525:
        Skill525(*this, false);
        return;
    case 526:
        Skill525(*this, true);
        return;
    case 527:
        Skill527(*this, false);
        return;
    case 528:
        Skill527(*this, true);
        return;
    case 530:
        Skill530(*this, false);
        return;
    case 531:
        Skill530(*this, true);
        return;
    case 532:
        if (MoveAirDive(*this)) {
            Stop();
            position.y = GroundHeight();
            SetSequence(2);
            return;
        }
        UpdateAirDive(*this, false);
        return;
    case 533:
        if (MoveAirDive(*this)) {
            Stop();
            position.y = GroundHeight();
            SetSequence(2);
            return;
        }
        UpdateAirDive(*this, true);
        return;
    // Test release on entry separately from the minimum and maximum holds.
    case 540:
        PrepareIceStrike(*this, false);
        if (sequence == 1) {
            if (!frame_time && !frame && !charging) {
                NextSequence();
                return;
            }
            if (!charging) {
                if (sequence_time >= 7) {
                    NextSequence();
                    return;
                }
            } else if (sequence_time >= 60) {
                NextSequence();
                return;
            }
        }
        CommitIceStrike(*this);
        return;
    case 541:
        PrepareIceStrike(*this, true);
        if (sequence == 1) {
            if (!frame_time && !frame && !charging) {
                NextSequence();
                return;
            }
            if (!charging) {
                if (sequence_time >= 7) {
                    NextSequence();
                    return;
                }
            } else if (sequence_time >= 60) {
                NextSequence();
                return;
            }
        }
        CommitIceStrike(*this);
        return;
    case 542:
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
        if (sequence <= 1 && !input.buttons[1]) {
            charging = 0;
        }
        if (Advance()) {
            SetAction(kFalling);
        }
        if (EnteredSequence(*this, 1)) {
            SetAction(kFalling);
            return;
        }
        if (sequence == 0 && !frame_time && frame == 6) {
            PlayCharacterSound(7);
            speed.x = -4.0f;
            speed.y = 8.0f;
            gravity.y = 0.5f;
            collision = kHitContact;
            float params[3] = {0, 0, 1.0f};
            Spawn(820, position.x + 30 * direction, position.y + 62, direction, 1, params, 3);
            SpendSpirit(200, 120);
            GainCardGauge(50);
        }
        return;
    case 545:
        Skill545(*this, false);
        return;
    case 546:
        Skill545(*this, true);
        return;
    case 547:
        Skill547(*this, false);
        return;
    case 548:
        Skill547(*this, true);
        return;
    case 550:
        Skill550(*this);
        return;
    case 551:
        Skill551(*this);
        return;
    case 560:
        Skill560(*this, false);
        return;
    case 561:
        Skill560(*this, true);
        return;
    case 562:
        Skill562(*this, false);
        return;
    case 563:
        Skill562(*this, true);
        return;
    case 565:
        Skill565(*this, false);
        return;
    case 566:
        Skill565(*this, true);
        return;
    case 567:
        Skill567(*this, false);
        return;
    case 568:
        Skill567(*this, true);
        return;
    case 570:
    case 572:
        if (MoveIceLeap(*this)) {
            FinishIceLeap(*this);
            return;
        }
        AdvanceIceLeap(*this, false);
        return;
    case 571:
    case 573:
        if (MoveIceLeap(*this)) {
            FinishIceLeap(*this);
            return;
        }
        AdvanceIceLeap(*this, true);
        return;
    case 599:
        Skill599(*this);
        return;

    case 600:
        CheckLedge();
        if (sequence <= 3) {
            SetSpellBackground(0, 2);
        }
        AdvanceOrIdle(*this);
        UpdateIcicleSpell(*this, false);
        return;
    case 650:
        if (sequence == 5) {
            CheckLedge();
        }
        if (sequence <= 3) {
            SetSpellBackground(0, 2);
        }
        if (sequence == 4) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(5);
                return;
            }
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 5)) {
            SetAction(kFalling);
            return;
        }
        UpdateIcicleSpell(*this, true);
        return;
    case 601:
        CheckLedge();
        SetSpellBackground(0, 2);
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            CastWithTimeStop(*this, 0, 195);
        }
        if (sequence == 2 && !frame_time && frame == 2) {
            PlayCharacterSound(100);
            float params[3] = {0, 0, 10.0f};
            Spawn(851, position.x + 100 * direction, GroundHeight(), direction, 1, params, 3);
            Spawn(851, position.x + 100 * direction, GroundHeight(), -direction, 1, params, 3);
        }
        return;
    case 602:
        Spell602(*this);
        return;
    case 652:
        Spell652(*this);
        return;
    case 603:
        Spell603(*this);
        return;
    case 604:
        Spell604(*this);
        return;
    case 654:
        Spell654(*this);
        return;
    case 605:
        Spell605(*this);
        return;
    case 655:
        Spell655(*this);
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
    case 610:
        Spell610(*this, false);
        return;
    case 660:
        Spell610(*this, true);
        return;
    case 613:
        Spell613(*this, false);
        return;
    case 663:
        Spell613(*this, true);
        return;
    case 695:
        Spell695(*this);
        return;
    case 696:
        Spell696(*this);
        return;

    // Story movement and attacks
    case 707:
        CheckLedge();
        if (speed.x > 12.0f) {
            speed.x -= 0.5;
            if (speed.x < 12.0f) {
                speed.x = 12.0f;
            }
        }
        if (Advance()) {
            SetAction(kStoryIdle);
            return;
        }
        if (sequence == 0 && !frame_time && frame == 3) {
            speed.x = 15.0f;
            DashBurst(*this, 80, 80);
        }
        if (sequence == 1) {
            DashDust(*this, false);
            if (sequence_time > 30) {
                NextSequence();
                return;
            }
        }
        if (sequence == 2) {
            BrakeForward(*this, 0.5f);
        }
        return;
    case 708:
        if (sequence == 0 || sequence == 2) {
            CheckLedge();
        }
        if (sequence == 2) {
            speed.x += 2.0;
            if (speed.x > 0) {
                speed.x = 0;
            }
        }
        if (!IsGrounded()) {
            DashDust(*this, true);
            speed.y -= 0.5;
            if (position.y + speed.y <= GroundHeight()) {
                if (speed.y < 0) {
                    speed.y = 0;
                    position.y = GroundHeight();
                    SetSequence(2);
                    return;
                }
            }
        }
        if (Advance()) {
            SetAction(kStoryIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            speed.x = -14.0f;
            speed.y = 4.0f;
            BackDashBurst(*this, 80);
        }
        return;
    case 710:
        Story710(*this);
        return;
    case 711:
        Story711(*this);
        return;
    case 712:
        if (sequence <= 1) {
            speed.x *= 0.98f;
            speed.y *= 0.98f;
        }
        if (sequence == 1) {
            if (sequence_time % 2 == 0 && sequence_time <= action_data[1] - 60) {
                float params[3];
                params[0] = static_cast<float>(RandomRange(360));
                params[1] = static_cast<float>(static_cast<float>(RandomRange(400)) + 200.0);
                params[2] = static_cast<float>(12.0 + (RandomRange(100) < 50 ? 0 : 1));
                Spawn(900, position.x + Cos(-params[0]) * params[1] * direction,
                      position.y + 100.0 + Sin(-params[0]) * params[1], direction, 1, params, 3);
            }
            if (sequence_time >= action_data[1]) {
                NextSequence();
                return;
            }
        }
        if (sequence == 3) {
#ifdef TH123_MATCH_RETAIL_LAYOUT
            int interval;
            int spread;
#else
            int interval = 2;
            int spread = 60;
#endif
            switch (g_Difficulty) {
            case 3:
                interval = 2;
                spread = 60;
                break;
            case 2:
                interval = 3;
                spread = 50;
                break;
            case 1:
                interval = 4;
                spread = 30;
                break;
            case 0:
                interval = 5;
                spread = 20;
                break;
            }
            if (sequence_time % interval == 0 && sequence_time < action_data[1]) {
                PlayCharacterSound(5);
                float params[3] = {
                    static_cast<float>(static_cast<float>(RandomRange(spread)) - 120.0),
                    static_cast<float>(RandomRange(75) * 0.1f + 12.5), 7.0f};
                Spawn(900, position.x + 50.0 - static_cast<float>(RandomRange(100)),
                      position.y + 170.0 + static_cast<float>(RandomRange(100)), direction, 1,
                      params, 3);
                Spawn(900, position.x + 50.0 - static_cast<float>(RandomRange(100)),
                      position.y + 170.0 + static_cast<float>(RandomRange(100)), -direction, 1,
                      params, 3);
                params[2] = 4.0f;
                Spawn(900, position.x, position.y + 220.0, direction, 1, params, 3);
            }
            if (sequence_time >= 150) {
                NextSequence();
                return;
            }
        }
        if (sequence == 4 && sequence_time >= 120) {
            NextSequence();
            return;
        }
        if (Advance()) {
            // Retail tests for a KO even though both paths resume the same fall.
            if (opponent->hp <= 0) {
                gravity.y = 0.5f;
                SetAction(kFalling);
            } else {
                gravity.y = 0.5f;
                SetAction(kFalling);
            }
        }
        if (EnteredSequence(*this, 1)) {
            float params[3] = {0, 0, 14.0f};
            Spawn(900, position.x, position.y + 100.0, direction, 1, params, 3);
            switch (g_Difficulty) {
            case 3:
                action_data[1] = 120;
                break;
            case 2:
                action_data[1] = 180;
                break;
            case 1:
                action_data[1] = 210;
                break;
            case 0:
                action_data[1] = 240;
                break;
            }
        }
        if (EnteredSequence(*this, 3)) {
            switch (g_Difficulty) {
            case 3:
                action_data[1] = 120;
                break;
            case 2:
                action_data[1] = 120;
                break;
            case 1:
                action_data[1] = 120;
                break;
            case 0:
                action_data[1] = 120;
                break;
            }
        }
        return;
    case 715:
        Story715(*this);
        return;
    case 720:
        Story720(*this);
        return;
    case 721:
        Story721(*this);
        return;
    case 725:
        Story725(*this);
        return;
    case 770:
        Story770(*this);
        return;
    case 780:
        Story780(*this);
        return;
    case 788:
        if (sequence == 15) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(16);
                ShakeCamera(2.0f);
                PlayCommonSound(22);
                return;
            }
        }
        if (sequence == 17 || sequence == 18) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                SetSequence(19);
                return;
            }
        }
        if (sequence == 20 && sequence_time >= 60) {
            NextSequence();
            return;
        }
        if (sequence >= 22 && sequence <= 25) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetAction(Character::kLand);
                return;
            }
        }
        if (Advance()) {
            SetAction(kStoryIdle);
            return;
        }
        if (EnteredSequence(*this, 17)) {
            speed.x = 0;
            speed.y = 12.0f;
            gravity.y = 2.0f;
        }
        if (EnteredSequence(*this, 22)) {
            SetSequence(6);
            return;
        }
        if (EnteredSequence(*this, 23)) {
            speed.y = 20.0f;
            gravity.y = 0.75f;
            CreateEffect(63, position.x, position.y, direction, 1);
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
            speed.x = 10.0f;
            speed.y = 25.0f;
            gravity.y = 0.2f;
        }
        return;
    case 795:
        Story795(*this);
        return;
    case 797:
        Story797(*this);
        return;
    case 798:
        Story798(*this);
        return;

    default:
        UpdateCommonAction();
        return;
    }

    Advance();
}
