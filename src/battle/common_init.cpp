#include "battle/character.h"

namespace {

__forceinline void PrepareJump(CharacterEx& player) {
    if (!player.preserve_speed) {
        player.Stop();
    }
    player.gravity.y = 0;
}

__forceinline void ResetHitPose(CharacterEx& player) {
    player.clamp_horizontal = true;
    player.clamp_vertical = true;
    player.rotation.z = 0;
}

__forceinline void GroundHit(CharacterEx& player, float speed) {
    player.speed.x = speed;
    player.speed.y = 0;
    player.knockback.x = 0;
    player.knockback.y = 0;
    ResetHitPose(player);
}

__forceinline void Launch(CharacterEx& player, float gravity) {
    player.speed.x = -player.knockback.x;
    player.speed.y = player.knockback.y;
    player.gravity.y = gravity;
}

__forceinline void ImpactEffects(CharacterEx& player) {
    player.CreateEffect(38, player.position.x - 50 * player.direction, player.position.y + 100,
                        player.direction, 1);
    player.CreateEffect(59, player.position.x - 50 * player.direction, player.position.y + 100,
                        player.direction, 1);
}

__forceinline void StopImpact(CharacterEx& player, float shake) {
    player.speed.x = 0;
    player.speed.y = 0;
    player.gravity.y = 0;
    player.ShakeCamera(shake);
    player.PlayCommonSound(22);
}

__forceinline void Guard(CharacterEx& player, float speed, bool allow_push) {
    player.collision = AttackObject::kNoContact;
    player.speed.x = speed;
    player.speed.y = 0;
    if (allow_push) {
        player.guard_push_used = false;
    }
    player.action_data[0] = 0;
}

__forceinline void Recover(CharacterEx& player, float speed) {
    player.Stop();
    player.speed.x = speed;
    player.speed.y = 12.5f;
    player.gravity.y = 0.75f;
    player.CreateEffect(61, player.position.x, player.position.y + 100, player.direction, 1);
    player.rotation.z = 0;
}

__forceinline void ResetDash(CharacterEx& player) {
    player.action_data[1] = 0;
    player.action_data[2] = 0;
    player.action_data[0] = 0;
}

__forceinline void Escape(CharacterEx& player) {
    player.Stop();
    player.CreateEffect(69, player.position.x, player.position.y + 100, player.direction, 1);
}

__forceinline void Boost(CharacterEx& player, float& value) {
    ++value;
    if (value > 4) {
        value = 4;
    }
    player.CreateEffect(130 + static_cast<short>(value), player.position.x, player.position.y,
                        1, 1);
}

__forceinline void ApplyItem(CharacterEx& player) {
    switch (player.action_data[0]) {
    case 4:
        Boost(player, player.armor_level);
        break;
    case 5:
        if (++player.spirit_bonus > 4) {
            player.spirit_bonus = 4;
        }
        player.CreateEffect(130 + player.spirit_bonus, player.position.x, player.position.y, 1, 1);
        break;
    case 10: {
        if (++player.speed_bonus > 4) {
            player.speed_bonus = 4;
        }
        float parameters[] = { 0, 0, 1 };
        player.Spawn(1010, player.position.x, player.position.y, player.direction, 1,
                     parameters, 3);
        player.CreateEffect(130 + player.speed_bonus, player.position.x, player.position.y, 1, 1);
        break;
    }
    case 17:
        player.yellow_tint_time = 240;
        break;
    case 18:
        Boost(player, player.power_level);
        break;
    case 19:
        // Further copies at level three extend the timer again.
        if (++player.rainbow_level >= 3) {
            player.rainbow_level = 3;
            player.rainbow_time += 420;
            player.CreateEffect(139, player.position.x, player.position.y, 1, 1);
        } else {
            player.CreateEffect(130 + player.rainbow_level, player.position.x, player.position.y,
                                1, 1);
        }
        break;
    }
}

__forceinline void PrepareCard(CharacterEx& player) {
    player.CreateEffect(71, player.position.x, player.position.y + 100, player.direction, 1);
    player.action_data[0] = 0;
    player.action_data[1] = 0;
    player.collision = AttackObject::kNoContact;
    player.Stop();
}

} // namespace

void CharacterEx::InitializeCommonAction() {
    switch (action) {
    case kIdle:
    case kStartCrouch:
    case kCrouching:
    case kStandUp:
        if (!preserve_speed) {
            Stop();
        }
        break;
    case kJump:
        if (movement_commands & kHighJump ||
            (input.buttons[3] > 0 && input.vertical < 0 && !input.horizontal)) {
            SetAction(kJumpCancel);
        } else {
            PrepareJump(*this);
        }
        break;
    case kJumpForward:
        if (movement_commands & kHighJumpForward ||
            (input.buttons[3] > 0 && input.vertical < 0 && direction * input.horizontal > 0)) {
            SetAction(kJumpCancelForward);
        } else {
            PrepareJump(*this);
        }
        break;
    case kJumpBack:
        if (movement_commands & kHighJumpBack ||
            (input.buttons[3] > 0 && input.vertical < 0 && direction * input.horizontal < 0)) {
            SetAction(kJumpCancelBack);
        } else {
            PrepareJump(*this);
        }
        break;
    case kLand:
        PlayCommonSound(30);
        Stop();
        break;
    case 50:
    case 57:
    case 63:
        GroundHit(*this, -15);
        break;
    case 52:
        GroundHit(*this, -25);
        break;
    case 53:
    case 59:
    case 65:
        action_data[0] = 0;
        action_data[1] = 0;
        GroundHit(*this, -25);
        break;
    case 56:
    case 62:
        GroundHit(*this, -10);
        break;
    case 54:
    case 60:
    case 66:
        GroundHit(*this, 0);
        break;
    case 51:
    case 55:
    case 58:
    case 61:
    case 64:
    case 67:
        GroundHit(*this, -20);
        break;
    case 70:
        Launch(*this, 0.8f);
        clamp_horizontal = true;
        clamp_vertical = true;
        action_data[0] = 0;
        if (speed.x > 0) {
            action_data[0] = 1;
        }
        if (speed.x < 0) {
            action_data[0] = -1;
        }
        rotation.z = 0;
        break;
    case 71:
        // Only the launch gravity differs from actions 73 and 88.
        Launch(*this, 0.5f);
        goto finish_spin_launch;
    case 72:
        Launch(*this, 1.3f);
        ResetHitPose(*this);
        break;
    case 74:
    case 75:
        Launch(*this, 0.8f);
        ResetHitPose(*this);
        break;
    case 76:
        // The wall impact uses the upper contact point and pauses the fighter.
        clamp_horizontal = true;
        clamp_vertical = true;
        AdvanceWeather();
        for (int i = 0; i < 5; ++i) {
            CreateEffect(201, position.x, position.y + 100, direction, 1);
        }
        ++action_data[0];
        center.x = center_x;
        center.y = center_y;
        hit_stop = 5;
        ImpactEffects(*this);
        StopImpact(*this, 2);
        rotation.z = 0;
        break;
    case 77:
        Launch(*this, 0.8f);
        center.x = center_x;
        center.y = center_y;
        ResetHitPose(*this);
        break;
    case 78:
        // Ground contact puts the particles at foot level.
        clamp_horizontal = true;
        clamp_vertical = true;
        AdvanceWeather();
        for (int i = 0; i < 5; ++i) {
            CreateEffect(201, position.x, position.y, direction, 1);
        }
        ++action_data[0];
        StopImpact(*this, 4);
        ImpactEffects(*this);
        rotation.z = 0;
        break;
    case 73:
    case 88:
        Launch(*this, 0.8f);
    finish_spin_launch:
        clamp_horizontal = true;
        clamp_vertical = true;
        action_data[0] = 7;
        rotation.z = 0;
        break;
    case 89:
        clamp_horizontal = true;
        clamp_vertical = true;
        AdvanceWeather();
        CreateEffect(58, position.x, position.y, direction, -1);
        for (int i = 0; i < 5; ++i) {
            CreateEffect(201, position.x, position.y + 100, direction, 1);
        }
        rotation.z = 0;
        break;
    case 97:
        AdvanceWeather();
        CreateEffect(58, position.x, position.y, direction, -1);
        for (int i = 0; i < 5; ++i) {
            CreateEffect(201, position.x, position.y, direction, 1);
        }
        rotation.z = 0;
        if (unknown_882[1] > 0) {
            SetAction(96);
        }
        break;
    case 98:
        Stop();
        air_moves = 0;
        action_data[0] = 0;
        break;
    case 99:
        Stop();
        air_moves = 0;
        action_values[0] = 0;
        action_values[1] = 0;
        action_values[2] = 0;
        action_values[3] = 0;
        action_values[4] = 0;
        action_data[3] = 0;
        action_data[4] = 0;
        ResetDash(*this);
        break;
    case 112:
    case 113:
    case 197:
    case 198:
    case 199:
        Stop();
        break;
    case 115:
        center.x = center_x;
        center.y = center_y;
        rotation.z = 0;
        break;
    case 140:
        speed.x = -11;
        action_data[0] = 0;
        speed.y = 0;
        ResetHitPose(*this);
        break;
    case 143:
    case 144:
        speed.x = -12;
        action_data[0] = 0;
        speed.y = 0;
        ResetHitPose(*this);
        break;
    case 145:
        clamp_horizontal = true;
        clamp_vertical = true;
        speed.x = -10;
        speed.y = 14;
        gravity.y = 0.5f;
        rotation.z = 0;
        break;
    case 149:
        clamp_horizontal = true;
        clamp_vertical = true;
        center.x = center_x;
        center.y = center_y;
        speed.x = -3;
        speed.y = 17.5f;
        gravity.y = 0.5f;
        break;
    case 150:
    case 154:
        Guard(*this, -6, true);
        break;
    case 151:
    case 155:
        Guard(*this, -10, true);
        break;
    case 152:
    case 156:
        Guard(*this, -13, true);
        break;
    case 153:
    case 157:
        Guard(*this, -14.5f, true);
        break;
    case kAirGuardAction:
        speed.x = -6;
        speed.y = 12;
        gravity.y = 0.75f;
        action_data[0] = 7;
        action_data[1] = 0;
        guard_push_used = false;
        break;
    // The second guard series preserves the previous push state.
    case 159:
    case 163:
        Guard(*this, -6, false);
        break;
    case 160:
    case 164:
        Guard(*this, -10, false);
        break;
    case 161:
    case 165:
        Guard(*this, -13, false);
        break;
    case 162:
    case 166:
        Guard(*this, -14.5f, false);
        break;
    case 167:
        speed.x = -6;
        speed.y = 8;
        gravity.y = 0.75f;
        action_data[0] = 7;
        break;
    case kRecoverForward:
        Recover(*this, 8);
        break;
    case kRecoverBack:
        Recover(*this, -8);
        break;
    case kDashForward:
        preserve_speed = 1;
        Stop();
        action_values[0] = 0;
        action_values[1] = 0;
        action_values[2] = 0;
        ResetDash(*this);
        break;
    case kDashBack:
    case kAirDashForward:
    case kAirDashBack:
        Stop();
        ResetDash(*this);
        break;
    case kJumpCancel:
    case kJumpCancelForward:
    case kJumpCancelBack:
    case 211:
    case 212:
        PrepareJump(*this);
        break;
    case kEscapeDown:
    case 221:
    case kEscapeDownBack:
        Escape(*this);
        break;
    case kEscapeForward:
        preserve_speed = 1;
        Escape(*this);
        ResetDash(*this);
        break;
    case kEscapeBack:
        Escape(*this);
        ResetDash(*this);
        break;
    case kEscapeAirBack:
    case kEscapeAirForward:
        Escape(*this);
        ResetDash(*this);
        break;
    case 690:
        Stop();
        if (cards > 0) {
            collision = kNoContact;
            UseFourColumnSkill();
        }
        break;
    case 691:
        // Item activation uses the card ID saved in the action data.
        collision = kNoContact;
        Stop();
        ApplyItem(*this);
        break;
    case 692:
        PrepareCard(*this);
        break;
    case 693:
        PrepareCard(*this);
        break;
    case 694:
        PrepareCard(*this);
        break;
    case 695:
        collision_limit = 1;
        collision = kNoContact;
        Stop();
        break;
    case 696:
        collision_limit = 1;
        collision = kNoContact;
        preserve_speed = 0;
        Escape(*this);
        pending_time_stop = 10;
        break;
    case 697:
        collision_limit = 1;
        collision = kNoContact;
        preserve_speed = 0;
        Escape(*this);
        break;
    case 698:
        action_data[0] = 0;
        collision_limit = 1;
        collision = kNoContact;
        preserve_speed = 0;
        Stop();
        break;
    case kStoryIdle:
        Stop();
        gravity.y = 0;
        collision = kHitContact;
        break;
    case 701:
    case 702:
    case 703:
        Stop();
        gravity.y = 0;
        break;
    case 704:
        if (!gravity.y) {
            gravity.y = 0.5f;
        }
        break;
    case 705:
        Stop();
        speed.x = story_walk_speed[0];
        break;
    case 706:
        Stop();
        speed.x = story_walk_speed[1];
        break;
    case 709:
        PlayCommonSound(30);
        Stop();
        break;
    case 789:
        action_data[4] = 0;
        Stop();
        break;
    case 790:
        action_data[0] = 0;
        Stop();
        break;
    case 795:
        action_data[0] = 0;
        break;
    case 796:
    case 799:
        action_values[0] = 0;
        Stop();
        break;
    }
}
