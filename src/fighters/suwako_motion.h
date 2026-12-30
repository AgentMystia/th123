#pragma once

#include "battle/hit_update.h"
#include "fighters/action_update.h"
#include "fighters/suwako_status.h"

namespace suwako_update {

using namespace action_update;

__forceinline void SlowWalk(Suwako& fighter) {
    if (fighter.speed.x > 0) {
        fighter.speed.x -= 0.75f;
        if (fighter.speed.x < 0) {
            fighter.speed.x = 0;
        }
    }
    if (fighter.speed.x < 0) {
        fighter.speed.x += 0.75f;
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
    }
}

// Forward walking repeats a short hop. Releasing forward only stops
// the next hop once Suwako has landed.
__forceinline void FrogJump(Suwako& fighter, float x, float y, float gravity) {
    if (fighter.sequence == 0) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 0 && !fighter.preserve_speed) {
        fighter.Stop();
    }
    if (fighter.sequence > 0) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            Land(fighter);
            return;
        }
    }
    fighter.Advance();
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(17);
        fighter.SetHorizontalSpeed(x);
        fighter.speed.y = y;
        fighter.gravity.y = gravity;
        fighter.preserve_speed = false;
    }
}

__forceinline void EndKnockdown(Suwako& player) {
    player.CheckLedge();
    if (player.sequence == 3) {
        if (player.channels.alpha > 3) {
            player.channels.alpha -= 3;
        } else {
            player.channels.alpha = 0;
        }
    }
    player.Advance();
    if (EnteredSequence(player, 2)) {
        if (player.control_mode == Character::kStoryOpponent) {
            if (player.cards == 3) {
                player.SetAction(199);
                player.knocked_out = 0;
                player.round_ready = true;
                float params[3] = {0, 0, 0};
                player.Spawn(948, player.position.x, player.position.y, player.direction, 1, params, 3);
                player.ShakeCamera(15);
                player.PlayCharacterSound(110);
                return;
            }
        }
        if (player.control_mode == Character::kStoryOpponent) {
            if (player.cards == 1) {
                player.SetAction(772);
                return;
            }
        }
        if (!player.hold_down && !player.skip_wakeup) {
            if (player.cards > 0 && player.control_mode == Character::kStoryOpponent &&
                player.hand[0].id >= 248) {
                player.RestoreHealth();
                player.flag_868 = false;
            }
            player.SetAction(199);
            player.knocked_out = 0;
            player.round_ready = true;
        }
        player.skip_wakeup = false;
    }
}

__forceinline void StartGroundDash(Suwako& fighter, bool back) {
    fighter.PlayCharacterSound(19);
    fighter.SetHorizontalSpeed(back ? -9 : 9);
    if (back ? fighter.direction * fighter.input.horizontal < 0
             : fighter.direction * fighter.input.horizontal > 0) {
        fighter.SetHorizontalSpeed(back ? -13 : 13);
    }
    fighter.collision = AttackObject::kHitContact;
}

__forceinline void LaunchHighJump(Suwako& fighter, float x, float y, float gravity, bool leaf) {
    fighter.PlayCharacterSound(17);
    fighter.SetHorizontalSpeed(x);
    fighter.speed.y = y;
    fighter.gravity.y = gravity;
    fighter.preserve_speed = false;
    if (leaf) {
        fighter.position.y += 100;
    }
    fighter.CreateEffect(63, fighter.position.x, fighter.position.y, fighter.direction, 1);
}

__forceinline void FrogHighJump(Suwako& fighter) {
    if (fighter.IsGrounded() || fighter.speed.y > 0) {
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
}

__forceinline void Flap(Suwako& fighter) {
    fighter.speed.y = 6;
    fighter.gravity.y = 0.3f;
    fighter.speed.x += fighter.action_values[1] * 6;
    if (fighter.speed.x > 8) {
        fighter.speed.x = 8;
    }
    if (fighter.speed.x < -8) {
        fighter.speed.x = -8;
    }
    if (fighter.weather == Character::kFreeGuardEscape) {
        fighter.SpendSpirit(50, 30);
    } else {
        fighter.SpendSpirit(50, 60);
    }
    fighter.TurnKeepingSpeed();
}

__forceinline void LandDive(Suwako& fighter, bool repeat) {
    fighter.collision = AttackObject::kHitContact;
    if (repeat) {
        if (fighter.sequence < 2) {
            fighter.SetSequence(2);
        } else {
            fighter.SetSequence(5);
        }
    } else {
        fighter.SetSequence(2);
    }
    fighter.PlayCharacterSound(8);
    fighter.ShakeCamera(8);
    fighter.position.y = fighter.GroundHeight();
    fighter.Stop();
    for (float i = 0; i < 10; ++i) {
        float params[3] = {i * 36 + static_cast<float>(RandomRange(20)),
                           static_cast<float>(RandomRange(5)) + 15, 4};
        fighter.Spawn(820, fighter.position.x, fighter.position.y, fighter.direction,
                      1 - 2 * (Sin(params[0]) >= 0), params, 3);
    }
}

__forceinline void DashFromDive(Suwako& fighter) {
    fighter.SetAction(200);
    fighter.SetSequence(1);
    StartGroundDash(fighter, false);
}

} // namespace suwako_update
