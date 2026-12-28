#include "battle/character.h"
#include "battle/info_manager.h"
#include "core/random.h"

namespace {

// A transition within Advance resets all three counters. Checking the
// sequence index alone would repeat the entry effects on each frame.
__forceinline bool EnteredSequence(const Character& player, short sequence) {
    return player.sequence_time == 0 && player.frame_time == 0 && player.frame == 0 &&
           player.sequence == sequence;
}

__forceinline void AdvanceTo(CharacterEx& player, short action) {
    if (player.Advance()) {
        player.SetAction(action);
    }
}

__forceinline void FinishSlide(CharacterEx& player, short action) {
    if (player.WallDirection() && player.struck_by_melee) {
        player.recoil_x = player.speed.x * 0.75f;
    }
    AdvanceTo(player, action);
}

__forceinline void Brake(CharacterEx& player, float amount) {
    if (player.speed.x < 0) {
        player.speed.x += amount;
        if (player.speed.x > 0) {
            player.speed.x = 0;
        }
    }
}

__forceinline void Slide(CharacterEx& player, float amount, short action) {
    player.CheckLedge();
    Brake(player, amount);
    FinishSlide(player, action);
}

__forceinline void ReverseSlide(CharacterEx& player, short action) {
    player.CheckLedge();
    if (player.speed.x > 0) {
        // This slide clears residual positive motion but allows overshoot.
        player.speed.x -= 1.5f;
        if (player.speed.x > 0) {
            player.speed.x = 0;
        }
    }
    FinishSlide(player, action);
}

__forceinline void GroundBounce(CharacterEx& player) {
    player.CheckLedge();
    if (player.speed.x < 0 && player.action_data[1] == 0) {
        player.speed.x += 1.5f;
        if (player.speed.x > 0) {
            player.speed.x = 0;
        }
    }
    if (player.speed.x > 0 && player.action_data[1] == 1) {
        player.speed.x -= 0.75f;
        if (player.speed.x < 0) {
            player.speed.x = 0;
        }
    }
    if (player.WallDirection() && player.speed.x < -8) {
        player.speed.x = -player.speed.x;
        player.action_data[1] = 1;
        player.ShakeCamera(2);
        player.PlayCommonSound(22);
    }
    AdvanceTo(player, Character::kIdle);
}

__forceinline void HitWall(CharacterEx& player, float amount, bool use_timer) {
    if (player.WallDirection() && player.speed.x < 0) {
        player.speed.x += amount;
        if (player.speed.x > 0) {
            player.speed.x = 0;
        }
        if (player.struck_by_melee) {
            if (use_timer) {
                player.recoil_x = player.action_data[0] * -2.0f;
            } else {
                player.recoil_x = player.speed.x;
            }
        }
    }
}

__forceinline void AirHit(CharacterEx& player) {
    if (player.action_data[0] > 0) {
        if (player.speed.x > 2) {
            player.speed.x -= 0.5f;
        }
        if (player.speed.x < 2) {
            player.speed.x = 2;
        }
    }
    if (player.action_data[0] < 0) {
        if (player.speed.x < -2) {
            player.speed.x += 0.5f;
        }
        if (player.speed.x > -2) {
            player.speed.x = -2;
        }
    }
    player.speed.y -= player.gravity.y;
    HitWall(player, 1, false);
    if (player.IsLanding()) {
        player.Stop();
        player.position.y = 0;
        player.SetAction(Character::kLand);
        return;
    }
    AdvanceTo(player, Character::kFalling);
}

__forceinline void SaveImpact(CharacterEx& player) {
    // The conversion precedes scaling, so fractional velocity is discarded.
    player.action_data[0] = static_cast<short>(player.speed.x) * 100;
    player.action_data[1] = static_cast<short>(player.speed.y) * 100;
    player.Stop();
}

__forceinline void ShortenBounceWeather(CharacterEx& player) {
    if (player.weather == 18) {
        g_WeatherTimer = static_cast<short>(g_WeatherTimer * 0.75f);
    }
}

__forceinline void KnockDown(CharacterEx& player, bool use_ground, float shake) {
    if (player.weather_bounce) {
        ShortenBounceWeather(player);
        SaveImpact(player);
        player.position.y = player.GroundHeight();
        player.SetAction(89);
        player.ShakeCamera(5);
        player.PlayCommonSound(22);
    } else {
        SaveImpact(player);
        player.position.y = use_ground ? player.GroundHeight() : 0;
        player.SetAction(97);
        player.ShakeCamera(shake);
        player.PlayCommonSound(22);
    }
}

__forceinline bool PastApex(CharacterEx& player) {
    if (player.sequence == 1 && player.speed.y < 2) {
        player.NextSequence();
        return true;
    }
    return false;
}

__forceinline bool BounceOffWall(CharacterEx& player) {
    if (player.WallDirection() && (player.speed.x <= -25 || player.weather_bounce)) {
        ShortenBounceWeather(player);
        player.SetAction(76);
        return true;
    }
    if (player.WallDirection() && player.speed.x <= -15) {
        player.SetAction(78);
        return true;
    }
    return false;
}

__forceinline void SelectAirSequence(CharacterEx& player) {
    if (player.speed.x == 0) {
        player.SetSequence(3);
    } else {
        player.SetSequence(2);
    }
}

__forceinline void UpdateSpinTimer(CharacterEx& player) {
    if (--player.action_data[0] < 0) {
        player.action_data[0] = 0;
    }
    HitWall(player, 2.5f, true);
}

// Landing and the end of a bounce issue the sound on opposite sides of
// SetAction. The virtual callback and the transform reset separate them.
__forceinline void LandSpin(CharacterEx& player, bool use_ground) {
    player.PlayCommonSound(22);
    SaveImpact(player);
    player.position.y = use_ground ? player.GroundHeight() : 0;
    player.SetAction(97);
    player.rotation.z = 0;
    player.ShakeCamera(2);
    player.Reset();
}

__forceinline void FinishBounce(CharacterEx& player, short action, bool use_ground) {
    SaveImpact(player);
    player.position.y = use_ground ? player.GroundHeight() : 0;
    player.SetAction(action);
    player.rotation.z = 0;
    player.ShakeCamera(2);
    player.Reset();
    player.PlayCommonSound(22);
}

__forceinline void ChooseWakeup(CharacterEx& player) {
    if (player.direction * player.input.horizontal > 0 &&
        (player.input.buttons[0] > 0 || player.input.buttons[1] > 0 ||
         player.input.buttons[2] > 0 || player.input.buttons[3] > 0)) {
        player.action_data[0] = 1;
    }
    if (player.direction * player.input.horizontal < 0 &&
        (player.input.buttons[0] > 0 || player.input.buttons[1] > 0 ||
         player.input.buttons[2] > 0 || player.input.buttons[3] > 0)) {
        player.action_data[0] = 2;
    }
}

__forceinline void Down(CharacterEx& player) {
    if (player.sequence == 3) {
        player.CheckLedge();
    }
    ChooseWakeup(player);
    if (player.sequence == 1 || player.sequence == 2) {
        player.speed.y -= player.gravity.y;
        if (player.IsLanding()) {
            player.position.y = player.GroundHeight();
            player.Stop();
            player.SetSequence(3);
            return;
        }
    }
    if (player.Advance()) {
        player.SetAction(98);
        if (player.knocked_out || player.skip_wakeup) {
            player.SetAction(99);
        }
    }
    if (EnteredSequence(player, 1)) {
        player.speed.x = player.action_data[0] * 0.005f;
        player.speed.y = -player.action_data[1] * 0.005f;
        player.gravity.y = 2;
    }
}

__forceinline void Wakeup(CharacterEx& player) {
    player.CheckLedge();
    if (player.weather != 15) {
        ChooseWakeup(player);
    } else {
        if (g_WeatherTimer > 10) {
            g_WeatherTimer -= 10;
        }
        if (player.hp > 0) {
            if (player.hp > 50) {
                player.hp -= 50;
            } else {
                player.hp = 1;
            }
        }
    }
    if (player.Advance()) {
        // Always enter the neutral recovery before the directional one.
        player.SetAction(199);
        if (player.action_data[0] == 1) {
            player.SetAction(197);
        }
        if (player.action_data[0] == 2) {
            player.SetAction(198);
        }
    }
}

__forceinline void EndKnockdown(CharacterEx& player) {
    player.CheckLedge();
    if (player.sequence == 3) {
        player.shadow = false;
        if (player.channels.alpha > 3) {
            player.channels.alpha -= 3;
        } else {
            player.channels.alpha = 0;
        }
    }
    player.Advance();
    if (EnteredSequence(player, 2)) {
        if (!player.hold_down && !player.skip_wakeup) {
            if (player.cards > 0 && player.control_mode == Character::kStoryOpponent &&
                player.hand[0].id >= 248) {
                player.RestoreHealth();
                player.flag_868 = false;
            }
            player.SetAction(199);
            player.knocked_out = false;
            player.round_ready = true;
        }
        player.skip_wakeup = false;
    }
}

__forceinline void AirGuard(CharacterEx& player) {
    player.speed.y -= player.gravity.y;
    if (player.IsLanding()) {
        player.SetAction(Character::kLand);
        player.position.y = 0;
        player.Stop();
        return;
    }
    if (player.action_data[0] > 0) {
        --player.action_data[0];
    }
    HitWall(player, 1, true);
    AdvanceTo(player, Character::kFalling);
}

__forceinline void ItemObject(CharacterEx& player, short id, float x, float y, char direction,
                              char layer) {
    float parameters[] = { 0, 0, 1 };
    player.Spawn(id, x, y, direction, layer, parameters, 3);
}

__forceinline void UpdateItem(CharacterEx& player) {
    player.CheckLedge();
    if (player.sequence == 1 && player.action_data[0] == 14) {
        player.strike_immunity = 1;
        player.projectile_immunity = 1;
        if (player.sequence_time % 7 == 0) {
            player.CreateEffect(135, player.position.x, player.position.y, player.direction, -1);
        }
        if (player.sequence_time % 5 == 0) {
            player.CreateEffect(136, RandomRange(200) + player.position.x - 100,
                                player.position.y, player.direction, 1);
        }
    }
    if (player.Advance()) {
        player.SetAction(Character::kIdle);
        // Card 2 triggers on completion. The other activations below
        // trigger when the animation enters its second sequence.
        switch (player.action_data[0]) {
        case 2:
            player.grayscale_time = 50;
            player.pending_time_stop = 2;
            ItemObject(player, 1002, 640, 480, 1, -2);
            player.PlayCommonSound(73);
            break;
        }
    }
    if (!EnteredSequence(player, 1)) {
        return;
    }
    switch (player.action_data[0]) {
    case 6:
        ItemObject(player, 1006, player.position.x, player.position.y, player.direction, 1);
        break;
    case 7:
        for (float i = 0; i < 3; ++i) {
            float parameters[] = { -105 - 30 * i, i * 3 + 10, 1 };
            player.Spawn(1007, player.position.x, player.position.y + 125,
                         player.direction, 1, parameters, 3);
        }
        break;
    case 14:
        player.strike_immunity = 2;
        player.projectile_immunity = 2;
        player.CreateEffect(70, player.position.x, player.position.y, player.direction, 1);
        if (g_WeatherId == Character::kNoWeather) {
            g_WeatherTimer = 999;
            if (g_ForecastId != Character::kNoWeather) {
                player.ActivateWeather(g_ForecastId, true);
            }
        } else {
            player.drain_weather = 1;
        }
        break;
    case 16:
        ItemObject(player, 1016, player.direction * 200 + player.position.x, player.position.y,
                   player.direction, 1);
        break;
    case 20:
        ItemObject(player, 1020, player.direction * 200 + player.position.x,
                   player.position.y + 1024, player.direction, -1);
        break;
    }
}

__forceinline void StoryIdle(CharacterEx& player) {
    player.CheckLedge();
    if (!player.speed.x) {
        player.preserve_speed = 0;
    }
    if (!player.preserve_speed) {
        player.Stop();
    } else {
        if (player.speed.x > 0) {
            player.speed.x -= 0.5f;
            if (player.speed.x < 0) {
                player.Stop();
                player.preserve_speed = 0;
            }
        }
        if (player.speed.x < 0) {
            player.speed.x += 0.5f;
            if (player.speed.x > 0) {
                player.Stop();
                player.preserve_speed = 0;
            }
        }
    }
    player.Advance();
}

__forceinline void StoryJump(CharacterEx& player) {
    if (!player.sequence) {
        player.CheckLedge();
    } else {
        player.speed.y -= player.gravity.y;
        if (player.IsLanding()) {
            player.SetAction(Character::kStoryIdle);
            player.position.y = player.GroundHeight();
            player.Stop();
            return;
        }
    }
    if (player.sequence == 1 && player.speed.y < 4) {
        player.NextSequence();
    }
    player.Advance();
    if (EnteredSequence(player, 1)) {
        player.speed.x = player.story_jump_speed.x;
        player.speed.y = player.story_jump_speed.y;
        player.gravity.y = player.story_jump_gravity;
    }
}

__forceinline void StoryEntry(CharacterEx& player, float x, char direction, short next) {
    if (player.sequence > 0 && player.sequence < 4) {
        player.speed.y -= player.gravity.y;
        if (player.IsLanding()) {
            player.PlayCommonSound(30);
            player.position.x = x;
            player.direction = direction;
            player.SetSequence(4);
            player.position.y = player.GroundHeight();
            player.Stop();
            return;
        }
    }
    if (player.Advance()) {
        player.SetAction(next);
        return;
    }
    if (EnteredSequence(player, 1)) {
        player.preserve_speed = 0;
        player.action_values[0] = x - player.position.x;
        player.speed.x = player.direction * (player.action_values[0] / 90);
        player.speed.y = 11.5f;
        player.gravity.y = 23.0f / 90;
    }
}

} // namespace

void CharacterEx::UpdateCommonAction() {
    switch (action) {
    // These transitions are individual switch entries. Grouping them would
    // change the targets in the action table.
    case 50: Slide(*this, 3, kIdle); break;
    case 51: Slide(*this, 3, kIdle); break;
    case 52: Slide(*this, 3, kIdle); break;
    case 53:
    case 59:
    case 65:
        GroundBounce(*this);
        break;
    case 54:
    case 60:
        CheckLedge();
        AdvanceTo(*this, kIdle);
        break;
    case 55:
    case 61:
        ReverseSlide(*this, kIdle);
        break;
    case 56:
    case 57:
    case 58:
        Slide(*this, 1.5f, kIdle);
        break;
    case 62: Slide(*this, 1.5f, kCrouching); break;
    case 63: Slide(*this, 1.5f, kCrouching); break;
    case 64: Slide(*this, 1.5f, kCrouching); break;
    case 66:
        CheckLedge();
        AdvanceTo(*this, kCrouching);
        break;
    case 67:
        ReverseSlide(*this, kCrouching);
        break;
    case 70:
        AirHit(*this);
        break;
    case 71:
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
        break;
    case 72:
        if (PastApex(*this)) {
            return;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            KnockDown(*this, false, 2);
            return;
        }
        HitWall(*this, 1, false);
        Advance();
        break;
    case 73:
        if (IsLanding()) {
            KnockDown(*this, false, 5);
            return;
        }
        Advance();
        if (EnteredSequence(*this, 1) && speed.y != 0) {
            SelectAirSequence(*this);
            return;
        }
        UpdateSpinTimer(*this);
        break;
    case 74:
        if (PastApex(*this)) {
            return;
        }
        if (BounceOffWall(*this)) {
            return;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            KnockDown(*this, false, 2);
            return;
        }
        Advance();
        break;
    case 75:
        if (IsLanding()) {
            KnockDown(*this, false, 5);
            return;
        }
        if (BounceOffWall(*this)) {
            return;
        }
        Advance();
        if (EnteredSequence(*this, 1) && speed.y != 0) {
            SelectAirSequence(*this);
            return;
        }
        break;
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
            speed.x = -3;
            speed.y = 10;
            gravity.y = 0.5f;
            direction = -direction;
        }
        break;
    case 77:
        rotation.z -= 30;
        speed.y -= gravity.y;
        if (IsLanding()) {
            if (weather_bounce) {
                FinishBounce(*this, 89, true);
            } else {
                LandSpin(*this, true);
            }
            return;
        }
        Advance();
        break;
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
            speed.x = -5;
            speed.y = 3;
            gravity.y = 0.5f;
            direction = -direction;
        }
        break;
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
        if (EnteredSequence(*this, 1) && speed.y != 0) {
            SelectAirSequence(*this);
            return;
        }
        UpdateSpinTimer(*this);
        break;
    case 89:
        if (sequence > 0) {
            rotation.z -= 40;
            speed.y -= gravity.y;
            if (IsLanding()) {
                FinishBounce(*this, 97, false);
                return;
            }
        }
        Advance();
        if (EnteredSequence(*this, 1)) {
            speed.x = action_data[0] * 0.0025f;
            speed.y = -action_data[1] * 0.0025f;
            gravity.y = 0.25f;
            center.x = center_x;
            center.y = center_y;
        }
        break;
    case 96:
    case 97:
        Down(*this);
        break;
    case 98:
        Wakeup(*this);
        break;
    case 99:
        EndKnockdown(*this);
        break;
    case 112:
    case 113:
        Advance();
        break;
    case 115:
        rotation.z -= 30;
        Advance();
        break;
    case 140:
        Slide(*this, 0.6f, kIdle);
        break;
    case 143:
        CheckLedge();
        Brake(*this, 0.6f);
        if (sequence == 1 && sequence_time >= 40) {
            NextSequence();
            return;
        }
        FinishSlide(*this, kIdle);
        break;
    case 144:
        Slide(*this, 0.6f, kIdle);
        break;
    case 145:
        if (PastApex(*this)) {
            return;
        }
        speed.y -= gravity.y;
        if (IsLanding()) {
            SaveImpact(*this);
            position.y = 0;
            SetAction(97);
            ShakeCamera(2);
            PlayCommonSound(22);
            return;
        }
        if (Advance()) {
            SetSequence(5);
        }
        break;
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
        Advance();
        break;
    case 150: Slide(*this, 0.6f, kIdle); break;
    case 151: Slide(*this, 0.6f, kIdle); break;
    case 152: Slide(*this, 0.6f, kIdle); break;
    case 153: Slide(*this, 0.6f, kIdle); break;
    case 154: Slide(*this, 0.6f, kCrouching); break;
    case 155: Slide(*this, 0.6f, kCrouching); break;
    case 156: Slide(*this, 0.6f, kCrouching); break;
    case 157: Slide(*this, 0.6f, kCrouching); break;
    case kAirGuardAction:
        AirGuard(*this);
        break;
    case 159:
    case 160:
    case 161:
    case 162:
        Slide(*this, 0.6f, kIdle);
        break;
    case 163:
    case 164:
    case 165:
    case 166:
        Slide(*this, 0.6f, kCrouching);
        break;
    case 167:
        AirGuard(*this);
        break;
    case kRecoverForward:
    case kRecoverBack:
        speed.y -= gravity.y;
        if (IsLanding()) {
            SetAction(kLand);
            position.y = 0;
            Stop();
            return;
        }
        Advance();
        if (EnteredSequence(*this, 1) && airborne) {
            SetAction(kFalling);
        }
        break;
    // Keep this separate from 54/60. VC8 merges the identical tails after
    // placing the first pair in the lower action table.
    case 690:
        CheckLedge();
        AdvanceTo(*this, kIdle);
        break;
    case 691:
        UpdateItem(*this);
        break;
    case 692:
        CheckLedge();
        if (sequence == 1) {
            card_gauge += 15;
            if (sequence_time % 15 == 0) {
                CreateEffect(153, position.x, position.y, direction, 1);
            }
            if (sequence_time % 10 == 0) {
                CreateEffect(152, position.x, position.y, direction, -1);
            }
            if (sequence_time >= 33) {
                NextSequence();
                return;
            }
        }
        AdvanceTo(*this, kIdle);
        if (EnteredSequence(*this, 1)) {
            card_gauge += 500;
            PlayCommonSound(56);
        }
        break;
    case 693:
        CheckLedge();
        if (sequence == 1 && sequence_time >= 40) {
            NextSequence();
            return;
        }
        AdvanceTo(*this, kIdle);
        if (EnteredSequence(*this, 1)) {
            regen_time = 250;
            PlayCommonSound(56);
        }
        break;
    case 694:
        CheckLedge();
        if (sequence == 1) {
            if (max_spirit < kFullSpirit) {
                rebuild_progress = kRepairTime - 1;
            }
            if (sequence_time >= 20) {
                NextSequence();
                return;
            }
        }
        AdvanceTo(*this, kIdle);
        if (EnteredSequence(*this, 1)) {
            PlayCommonSound(56);
            spirit_recovery_time = 360;
        }
        break;
    case 697:
        CheckLedge();
        if (sequence == 1 && sequence_time >= 25) {
            speed.x = 15;
            NextSequence();
            return;
        }
        if (sequence >= 2) {
            speed.x -= 0.5f;
            if (speed.x < 0) {
                speed.x = 0;
            }
        }
        AdvanceTo(*this, kIdle);
        if (EnteredSequence(*this, 1)) {
            PlayCommonSound(72);
            CreateEffect(138, direction * attack_frame->effect_x + position.x,
                         position.y - attack_frame->effect_y, direction, 1);
        }
        if (EnteredSequence(*this, 3)) {
            PlayCommonSound(29);
        }
        break;
    case 698:
        // Drain the opponent once per activation.
        CheckLedge();
        if (sequence >= 1) {
            speed.x -= 0.5f;
            if (speed.x < 0) {
                speed.x = 0;
            }
        }
        if (sequence == 2 && !action_data[0] &&
            (collision == kHitContact || collision == kArmoredHit) &&
            opponent->control_mode != kStoryOpponent) {
            opponent->SpendCardGauge(500);
            ++action_data[0];
        }
        AdvanceTo(*this, kIdle);
        if (EnteredSequence(*this, 1)) {
            speed.x = 10;
        }
        if (EnteredSequence(*this, 2)) {
            PlayCommonSound(29);
        }
        break;
    case kStoryIdle:
        StoryIdle(*this);
        break;
    case 701:
    case 702:
    case 703:
        StoryJump(*this);
        break;
    case 704:
        speed.y -= gravity.y;
        if (IsLanding()) {
            SetAction(709);
            Stop();
            position.y = GroundHeight();
            return;
        }
        Advance();
        break;
    case 705:
        CheckLedge();
        speed.x = story_walk_speed[0];
        Advance();
        break;
    case 706:
        CheckLedge();
        speed.x = story_walk_speed[1];
        Advance();
        break;
    case 709:
        CheckLedge();
        AdvanceTo(*this, kStoryIdle);
        break;
    case 789:
        Stop();
        Advance();
        if (!frame && !frame_time && return_to_idle) {
            SetAction(kIdle);
            return_to_idle = 0;
        }
        break;
    case 790:
        if (sequence == 1) {
            if (position.y > 1580) {
                speed.y = 0;
                position.y = 1580;
            }
            if (action_data[0] == 1) {
                direction = 1;
                NextSequence();
            }
        }
        if (sequence == 2) {
            speed.y -= gravity.y;
            if (IsLanding()) {
                PlayCommonSound(30);
                SetSequence(3);
                position.y = GroundHeight();
                Stop();
                return;
            }
        }
        if (Advance()) {
            SetAction(kIdle);
            return;
        }
        if (EnteredSequence(*this, 1)) {
            speed.y = 25;
            action_data[4] = 0;
            CreateEffect(63, position.x, position.y, direction, 1);
        }
        break;
    case 796:
        StoryEntry(*this, 800, -1, kStoryIdle);
        break;
    case 799:
        StoryEntry(*this, 480, 1, 789);
        break;
    }
}
