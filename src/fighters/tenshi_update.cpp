#include "fighters/tenshi.h"

#include "battle/environment.h"
#include "battle/screen_fade.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/flight_update.h"
#include "fighters/spell_update.h"
#include "fighters/story_update.h"
// Keep regular inline <math.h> helpers out-of-line inside __forceinline action helpers,
// matching VC8's inliner cutoff for fabs(float) and sinf(float) inside Tenshi::Update.
#pragma inline_depth(0)
#include "fighters/tenshi_shots.h"
#include "fighters/tenshi_skills.h"
#include "fighters/tenshi_spells.h"
#include "fighters/tenshi_story.h"
#include "sound/track.h"

using namespace action_update;
using namespace flight_update;
using namespace tenshi_update;

void Tenshi::Update() {
    if (position.y <= GroundHeight() &&
        !(attack_frame->frame_flags & CharacterFrameData::kAirborne)) {
        unknown_92c = false;
    }
    center_x = 0;
    center_y = 95;
    unknown_91c = 0;

    if (unknown_91a > 0 && (action <= 524 || action >= 530)) {
        --unknown_91a;
    }
    if (unknown_920[1] > 0) {
        card_gain_scale = 0;
        --unknown_920[1];
        stagger_scale = 0;
        defense_scale *= 0.75f;
        guard_lock = 1;
    }
    if (IsHit() || unknown_920[0] <= 0 || opponent->hp <= 0) {
        unknown_91a = 0;
    }
    if (hp <= 0 || opponent->hp <= 0) {
        unknown_920[1] = 0;
    }
    if (action >= 600 && action <= 689 && (action != 606 || sequence < 1)) {
        unknown_920[1] = 0;
    }
    if (hp <= 0 && control_mode == kStoryOpponent && action >= 70 && action <= 149) {
        if (cards > 0 && (hand[0].id <= 15 || hand[0].id >= 248)) {
            SetWeather(21);
        }
        unknown_918 = false;
    }
    if (control_mode == kStoryOpponent && cards == 1 && unknown_92e == 0 && hp <= 0 &&
        hand[0].id >= 16 && hand[0].id <= 19) {
        unknown_92e = 1;
        float params[3] = {0, 0, 0};
        Spawn(997, position.x, position.y + 100, direction, 1, params, 3);
        FadeStageTrack(2000, 0);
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
        SetHorizontalSpeed(4.5f);
        break;

    case 5:
        CheckLedge();
        SetHorizontalSpeed(-4.5f);
        break;

    case 6:
        Jump(*this, 0, 16.5f, 0.7f);
        return;

    case 7:
        Jump(*this, 6, 16.5f, 0.7f);
        return;

    case 8:
        Jump(*this, -6, 16.5f, 0.7f);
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

    case 99:
        CheckLedge();
        if (sequence == 3) {
            if (channels.alpha > 3) {
                channels.alpha -= 3;
            } else {
                channels.alpha = 0;
            }
        }
        if (sequence == 4 && unknown_92e == 2) {
            ++action_data[0];
            if (action_data[0] == 300) {
                FadeOut(-1, 20);
                ShakeCamera(10);
                PlayCharacterSound(54);
                action_data[0] = 0;
                float params[3];
                params[0] = 0;
                params[1] = 0;
                for (float i = 0; i < 8; ++i) {
                    params[2] = i;
                    Spawn(962, i * 160 + 80, 0, 1, -1, params, 3);
                }
                NextSequence();
                action_data[0] = 0;
            }
            if (action_data[0] >= 280) {
                action_data[1] = 3;
                PlayCharacterSound(56);
            } else if (action_data[0] >= 180) {
                if (action_data[0] % 10 == 0) {
                    PlayCharacterSound(18);
                    ShakeCamera(4);
                }
                action_data[1] = 2;
            } else if (action_data[0] >= 60) {
                if (action_data[0] % 10 == 0) {
                    PlayCharacterSound(18);
                    ShakeCamera(2);
                }
                action_data[1] = 1;
            }
        }
        if (sequence == 5) {
            if (action_data[0] % 10 == 0) {
                ShakeCamera(10);
            }
            ++action_data[0];
            for (int i = 0; i < 8; ++i) {
                unknown_890[i] += 40;
                if (unknown_890[i] >= 1000) {
                    SetAction(750);
                    ChangeStage(6, 0);
                    opponent->position.x = 480;
                    opponent->position.y = opponent->GroundHeight();
                    opponent->direction = 1;
                    opponent->Stop();
                    opponent->SetAction(0);
                    position.y = GroundHeight() + 150;
                    direction = -1;
                    position.x = 800;
                    Stop();
                    return;
                }
            }
        }
        Advance();
        if (EnteredSequence(*this, 2)) {
            if (control_mode == kStoryOpponent && cards == 1 &&
                hand[0].id >= 16 && hand[0].id <= 19) {
                SetSequence(4);
                return;
            }
            if (!hold_down && !skip_wakeup) {
                if (cards > 0 && control_mode == kStoryOpponent &&
                    hand[0].id >= 248) {
                    RestoreHealth();
                    flag_868 = false;
                }
                SetAction(199);
                knocked_out = 0;
                round_ready = true;
            }
            skip_wakeup = false;
        }
        return;

    case 197:
        if ((!sequence && frame <= 1) || sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                SetSequence(2);
                return;
            }
        }
        if (FinishWakeup(*this)) {
            return;
        }
        if (sequence == 2 && frame == 2 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        if (!sequence && frame == 2 && !frame_time) {
            speed.y = 6;
            speed.x = 14.5f;
            gravity.y = 0.5f;
        }
        return;

    case 198:
        if ((!sequence && frame <= 1) || sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                SetSequence(2);
                return;
            }
        }
        if (FinishWakeup(*this)) {
            return;
        }
        if (sequence == 2 && frame == 2 && !frame_time) {
            FaceAfterWakeup(*this);
        }
        if (!sequence && frame == 2 && !frame_time) {
            speed.y = 6;
            speed.x = -14.5f;
            gravity.y = 0.5f;
        }
        return;

    case 199:
        CheckLedge();
        if (FinishWakeup(*this)) {
            return;
        }
        if (!sequence && frame == 10 && !frame_time) {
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
                    return;
                } else {
                    SetAction(211);
                    return;
                }
            }
            ++action_data[0];
            if ((direction * input.horizontal <= 0 && action_data[0] > 1) ||
                action_data[0] > 45) {
                SetAction(204);
                return;
            }
        }
        if (!sequence && frame == 4 && !frame_time) {
            SetHorizontalSpeed(11);
            DashBurst(*this, 80, 80);
        }
        return;

    case 201:
        if (!sequence || sequence == 3) {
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
            SetAction(0);
            speed.x = 0;
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-12);
            speed.y = 4;
            gravity.y = 0.5f;
            BackDashBurst(*this, 80);
        }
        return;

    case 202:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Stop();
            position.y = GroundHeight();
            SetAction(Character::kLand);
            return;
        }
        if (sequence == 1 || sequence == 2) {
            DashDust(*this, false);
        }
        Advance();
        if (!sequence && EnteredFrame(*this, 3)) {
            action_data[0] = 0;
            SetHorizontalSpeed(11);
            speed.y = 4;
            gravity.y = 0.5f;
            DashBurst(*this, 80, 110);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;

    case 203:
        if (EndAirDash(*this)) {
            return;
        }
        if (sequence < 3) {
            DashDust(*this, true);
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-11);
            speed.y = 4;
            gravity.y = 0.5f;
            CreateEffect(125, position.x, position.y + 120, -direction, 1);
            CreateEffect(126, position.x, position.y + 120, -direction, 1);
            PlayCommonSound(31);
        }
        if (EnteredSequence(*this, 2)) {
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
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 0, 22.5f, 0.85f);
        return;

    case 209:
    case 221:
        HighJumpOrLand(*this, 10, 18, 0.85f);
        return;

    case 210:
    case 222:
        HighJumpOrLand(*this, -10, 18, 0.85f);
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
            if (action_values[0] > 12) {
                action_values[0] = 12;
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
        if (IsLanding()) {
            position.y = GroundHeight();
            speed.y = 0;
            if (sequence < 5) {
                Reset();
                SetAction(215);
            } else {
                SetAction(Character::kLand);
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
        if (!AdvanceFlight(*this)) {
            return;
        }
        action_data[1] = static_cast<short>(Atan2(
            opponent->position.y + 100 - position.y,
            (opponent->position.x - position.x) * direction));
        if (sequence == 5 || sequence == 6) {
            speed.y -= gravity.y;
        }
        if (sequence > 0 && sequence < 5) {
            Steer(*this, 0.25f, 0.75f);
            action_values[0] += 0.3f;
            if (action_values[0] > 12) {
                action_values[0] = 12;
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
        if (sequence == 0) {
            CheckLedge();
        }
        if (IsLanding()) {
            Land(*this);
            return;
        }
        HighJump(*this, 0, 22.5f, 0.85f);
        return;

    case 223:
        CheckLedge();
        preserve_speed = true;
        Advance();
        if (sequence == 1) {
            DashDust(*this, false);
            ++action_data[0];
            if ((direction * input.horizontal <= 0 && action_data[0] > 11) ||
                action_data[0] > 45) {
                SetAction(204);
                return;
            }
        }
        if (!sequence && frame == 5 && !frame_time) {
            SetHorizontalSpeed(5.5f);
            DashBurst(*this, 80, 80);
        }
        return;

    case 224:
        if (!sequence || sequence == 3) {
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
            SetAction(0);
            speed.x = 0;
            return;
        }
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-10);
            speed.y = 4;
            gravity.y = 0.3f;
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
            SetAction(Character::kLand);
            return;
        }
        if (sequence >= 2) {
            DashDust(*this, true);
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            SetHorizontalSpeed(-11);
            speed.y = 4;
            gravity.y = 0.5f;
            CreateEffect(125, position.x, position.y + 120, -direction, 1);
            CreateEffect(126, position.x, position.y + 120, -direction, 1);
            PlayCommonSound(31);
        }
        if (EnteredSequence(*this, 2)) {
            TurnKeepingSpeed();
        }
        return;

    case 226:
        if (EndAirDash(*this)) {
            return;
        }
        if (sequence == 1) {
            DashDust(*this, false);
        }
        AdvanceOrFall(*this);
        if (!sequence && EnteredFrame(*this, 3)) {
            action_data[0] = 0;
            SetHorizontalSpeed(11);
            speed.y = 4;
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
        if (EnteredFrame(*this, 3)) {
            PlayCommonSound(28);
            preserve_speed = false;
        }
        return;

    case 301:
        CheckLedge();
        if (!input.buttons[0]) {
            charging = 0;
        }
        if (CheckAttackTransition(false)) {
            return;
        }
        if (preserve_speed) {
            BrakeSlide(*this, 0.5f);
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(0);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                if (charging) {
                    NextSequence();
                    CreateEffect(62, position.x + direction * attack_frame->effect_x,
                                 position.y - attack_frame->effect_y, direction, 1);
                    return;
                }
                speed.x = 15;
                preserve_speed = false;
            }
            if (EnteredFrame(*this, 5)) {
                PlayCommonSound(29);
            }
            if (frame > 3) {
                BrakeForward(*this, 1);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 1)) {
                speed.x = 16.5f;
                preserve_speed = false;
            }
            if (EnteredFrame(*this, 2)) {
                PlayCommonSound(29);
            }
            if (frame > 1) {
                BrakeForward(*this, 1);
            }
        }
        return;

    case 302:
        if ((!sequence && (frame <= 3 || frame >= 8)) || sequence == 1) {
            CheckLedge();
        }
        if (CheckAttackTransition(true)) {
            return;
        }
        if (preserve_speed) {
            BrakeSlide(*this, 0.5f);
        }
        if (!input.buttons[0]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(0);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 2) && charging) {
                NextSequence();
                CreateEffect(62, position.x - 65 * direction,
                             position.y + 140, direction, 1);
                return;
            }
            if (frame >= 7) {
                BrakeForward(*this, 1);
            }
            if (EnteredFrame(*this, 4)) {
                speed.x = 10;
                preserve_speed = false;
            }
            if (EnteredFrame(*this, 7)) {
                PlayCommonSound(29);
            }
        }
        if (sequence == 1) {
            if (frame >= 3) {
                BrakeForward(*this, 1);
            }
            if (EnteredFrame(*this, 2)) {
                speed.x = 20;
                preserve_speed = false;
                PlayCommonSound(29);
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
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (!sequence) {
            if (speed.x > 0) {
                BrakeForward(*this, 2);
            }
        } else {
            if (speed.x > 0) {
                BrakeForward(*this, 0.75f);
            }
        }
        if (!input.buttons[0]) {
            charging = 0;
        }
        AdvanceOrIdle(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(0);
            return;
        }
        if (!sequence) {
            if (EnteredFrame(*this, 4)) {
                PlayCommonSound(29);
                speed.x = 5;
            }
            if (EnteredFrame(*this, 3) && charging == 1) {
                NextSequence();
                CreateEffect(62, position.x + direction * attack_frame->effect_x,
                             position.y - attack_frame->effect_y, direction, 1);
                return;
            }
            if (frame >= 4) {
                BrakeForward(*this, 0.2f);
            }
        }
        if (sequence == 1) {
            if (EnteredFrame(*this, 2)) {
                PlayCommonSound(29);
                speed.x = 10;
            }
            if (frame >= 2) {
                BrakeForward(*this, 0.2f);
            }
        }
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

    case 306:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (EnteredFrame(*this, 2)) {
            PlayCommonSound(27);
        }
        return;

    case 307:
        if (!input.buttons[0]) {
            charging = 0;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        if (!sequence) {
            if (frame >= 3) {
                speed.x -= 0.5f;
                if (speed.x < 2) {
                    speed.x = 2;
                }
                if (frame <= 6 && action_data[0] > 0) {
                    if (action_data[0] % 10 == 1) {
                        PlayCommonSound(29);
                    }
                    ++action_data[0];
                }
                if (frame <= 9 && speed.y <= -3) {
                    speed.y = -3;
                }
            }
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            SetAction(9);
            return;
        }
        if (!sequence && EnteredFrame(*this, 3)) {
            float params[4] = {0, 150, 0, 0};
            Spawn(848, position.x, position.y, direction, 1, params, 4);
            params[0] = 120;
            Spawn(848, position.x, position.y, direction, 1, params, 4);
            params[0] = 240;
            Spawn(848, position.x, position.y, direction, 1, params, 4);
            speed.x = 15;
            speed.y = 8;
            gravity.y = 0.5f;
            action_data[0] = 1;
        }
        return;

    case 308:
        if (sequence == 2) {
            CheckLedge();
        }
        if (!input.buttons[0]) {
            charging = 0;
        }
        if (sequence == 1 && IsLanding()) {
            NextSequence();
            position.y = GroundHeight();
            Stop();
            ShakeCamera(5);
            SpawnRockBurst(*this, position.x, position.y, 8, 45, 20, 1);
            PlayCharacterSound(2);
        }
        AdvanceOrFall(*this);
        if (EnteredSequence(*this, 1)) {
            speed.x = 0;
            speed.y = -25;
        }
        return;

    case 309:
        speed.y -= gravity.y;
        if (IsLanding()) {
            Land(*this);
            return;
        }
        AdvanceOrFall(*this);
        if (!sequence && EnteredFrame(*this, 2)) {
            PlayCommonSound(29);
            speed.y = 8.5f;
            gravity.y = 0.5f;
        }
        return;

    case 310:
        if (sequence < 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                speed.y = 0;
                position.y = GroundHeight();
                SetSequence(2);
                return;
            }
        }
        if (sequence == 2) {
            BrakeForward(*this, 0.5f);
        }
        AdvanceOrFall(*this);
        if (sequence == 1 && EnteredFrame(*this, 0) && collision_limit > 0) {
            collision = AttackObject::kNoContact;
            PlayCommonSound(28);
        }
        return;

    case 320:
        if (InterruptGroundAttack(*this, false)) {
            return;
        }
        if (frame >= 2) {
            BrakeForward(*this, 3);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 1)) {
            PlayCommonSound(28);
        }
        if (EnteredFrame(*this, 2)) {
            speed.x = 17.5f;
            preserve_speed = false;
        }
        return;

    case 321:
        if (InterruptGroundAttack(*this, true)) {
            return;
        }
        if (frame >= 3) {
            BrakeForward(*this, 1);
        }
        AdvanceOrIdle(*this);
        if (EnteredFrame(*this, 3)) {
            speed.x = 15;
            PlayCommonSound(29);
            preserve_speed = false;
        }
        if (EnteredFrame(*this, 5)) {
            speed.x = 0;
        }
        return;

    // Shots
    case 400:
        LightShot(*this);
        return;
    case 401:
        HeavyShot(*this);
        return;
    case 402:
        StrongShot(*this);
        return;
    case 404:
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2 && !input.buttons[1]) {
            charging = 0;
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            SetSequence(2);
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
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
        AirShotFrames(*this, false, -30, 30, 15, 6);
        return;
    case 405:
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2 && !input.buttons[1]) {
            charging = 0;
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            SetSequence(2);
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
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
        AirShotFrames(*this, true, -10, 10, 17.5f, 4);
        return;
    case 406:
        if (sequence == 2) {
            CheckLedge();
        }
        if (sequence < 2 && !input.buttons[1]) {
            charging = 0;
        }
        speed.y -= gravity.y;
        if (IsLanding() && sequence < 2) {
            SetSequence(2);
            air_moves = 0;
            position.y = GroundHeight();
            Stop();
            return;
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
        AirShotFrames(*this, true, 25, 60, 17.5f, 4);
        return;
    case 408:
        DrillShot(*this);
        return;
    case 409:
        AirDrillFall(*this);
        return;
    case 410:
        GroundLaserShot(*this, false);
        return;
    case 411:
        GroundLaserShot(*this, true);
        return;
    case 412:
        GroundSwordRing(*this);
        return;
    case 414:
        AirLaserShot(*this);
        return;
    case 415:
        AirLaserShot(*this);
        return;
    case 416:
        AirSwordRing(*this);
        return;
    case 418:
        ChargeDashEnd(*this);
        return;

    // Skills
    case 500:
        GroundSeismicSkill(*this, 15);
        return;
    case 501:
        GroundSeismicSkill(*this, 30);
        return;
    case 502:
        if (sequence == 1) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                NextSequence();
                return;
            }
        }
        AirSeismicBody(*this, 15);
        return;
    case 503:
        if (sequence == 1) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                NextSequence();
                return;
            }
        }
        AirSeismicBody(*this, 30);
        return;
    case 505:
        EarthPillarBarrage(*this);
        return;
    case 506:
        EarthPillarBurst(*this);
        return;
    case 510:
        ScarletBeamSkill(*this, 0);
        return;
    case 511:
        ScarletBeamSkill(*this, -30);
        return;
    case 514:
        BeamRecoilRecovery(*this);
        return;
    case 520:
        GroundKeystoneSkill(*this, 150, 0);
        return;
    case 521:
        GroundKeystoneSkill(*this, 300, 8);
        return;
    case 522:
        if (sequence == 1) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                NextSequence();
                return;
            }
        }
        AirKeystoneBody(*this, 150, 0);
        return;
    case 523:
        if (sequence == 1) {
            CheckLedge();
        } else {
            speed.y -= gravity.y;
            if (IsLanding()) {
                position.y = GroundHeight();
                Stop();
                NextSequence();
                return;
            }
        }
        AirKeystoneBody(*this, 300, 8);
        return;
    case 525:
        OrbitingStonesSkill(*this);
        return;
    case 526:
        GuardBarrierSkill(*this, false, 1, 45, 25);
        return;
    case 527:
        GuardBarrierSkill(*this, false, 2, 120, 50);
        return;
    case 528:
        GuardBarrierSkill(*this, true, 1, 45, 25);
        return;
    case 529:
        GuardBarrierSkill(*this, true, 2, 60, 50);
        return;
    case 530:
    case 531:
        ScarletAuraSkill(*this);
        return;
    case 540:
        SwordThrowSkill(*this, false, 3);
        return;
    case 541:
        SwordThrowSkill(*this, false, 10);
        return;
    case 542:
        SwordThrowSkill(*this, true, 3);
        return;
    case 543:
        SwordThrowSkill(*this, true, 10);
        return;
    case 545:
        LightningSkySkill(*this, false, 1, 12, 40, 0);
        return;
    case 546:
        LightningSkySkill(*this, false, 2, 18, 120, 100);
        return;
    case 547:
        LightningSkySkill(*this, true, 1, 12, 40, 0);
        return;
    case 548:
        LightningSkySkill(*this, true, 2, 18, 120, 100);
        return;
    case 550:
        EarthSpireSkill(*this, false);
        return;
    case 551:
        EarthSpireSkill(*this, true);
        return;
    case 560:
        SwordDashSkill(*this, false);
        return;
    case 561:
        SwordDashSkill(*this, true);
        return;
    case 565:
        SwordComboSkill(*this, false);
        return;
    case 566:
        SwordComboSkill(*this, true);
        return;
    case 567:
        AirSwordLaserSkill(*this);
        return;
    case 570:
        RisingSwordsSkill(*this, false, false);
        return;
    case 571:
        RisingSwordsSkill(*this, true, false);
        return;
    case 572:
        RisingSwordsSkill(*this, false, true);
        return;
    case 573:
        RisingSwordsSkill(*this, true, true);
        return;
    case 599:
        SwordWaveSkill(*this);
        return;

    // Spells
    case 600:
        EarthPulse(*this);
        return;
    case 601:
        WorldCreationStrike(*this);
        return;
    case 602:
        RisingRockSlash(*this);
        return;
    case 603:
        QuakeStomp(*this);
        return;
    case 604:
        ScarletWeatherRapture(*this);
        return;
    case 605:
        KeystoneDrop(*this);
        return;
    case 606:
        CelestialArmor(*this);
        return;
    case 607:
        WeatherDrainSpell(*this, false);
        return;
    case 657:
        SetSpellBackground(2, 2);
        if (sequence == 1) {
            if (g_WeatherTimer >= 5) {
                g_WeatherTimer -= 5;
            }
            if (sequence_time >= 120) {
                NextSequence();
                return;
            }
        }
        if (sequence == 2 && sequence_time >= 40) {
            NextSequence();
            return;
        }
        if (sequence == 3 || sequence == 4) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                Stop();
                position.y = GroundHeight();
                SetSequence(5);
                return;
            }
        }
        WeatherDrainBody(*this, true);
        return;
    case 608:
        ScarletBladeCombo(*this);
        return;
    case 609:
        SwordBarrageSpell(*this, false);
        return;
    case 659:
        SwordBarrageSpell(*this, true);
        return;
    case 695:
        SystemCard(*this, 6);
        return;
    case 696:
        SystemCardFollowUp(*this);
        return;

    // Story
    case 710:
        StoryPillarWave(*this);
        return;
    case 720:
        StoryGroundSlam(*this);
        return;
    case 730:
        StorySwordSweep(*this);
        return;
    case 731:
        StorySwordJump(*this);
        return;
    case 740:
        StoryPillarRaise(*this);
        return;
    case 741:
        StoryPillarVolley(*this);
        return;
    case 750:
        StoryFinalReveal(*this);
        return;
    case 770:
        StoryCardStart(*this);
        return;
    case 771:
        StoryCardFadeOut(*this);
        return;
    case 780:
        StoryDropImpact(*this);
        return;
    case 781:
        StoryShockwavePose(*this, 11, 10, false);
        return;
    case 782:
        StoryShockwavePose(*this, 9, 12, true);
        return;
    case 788:
        StoryCameraPan(*this);
        return;
    case 795:
        StoryDropBounce(*this, Character::kStoryIdle, -1);
        return;
    case 797:
        StoryDropBounce(*this, Character::kIdle, 480);
        return;
    case 798:
        StoryDropBounce(*this, Character::kStoryIdle, 800);
        return;

    default:
        UpdateCommonAction();
        return;
    }

    Advance();
}

#pragma inline_depth()
