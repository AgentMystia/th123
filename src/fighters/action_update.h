#pragma once

#include "battle/character.h"
#include "core/random.h"

// Action entry tests describe the animation state *after* an advance.
// SetFrame and SetSequence can immediately change the next test in a tick.
namespace action_update {

__forceinline bool EnteredSequence(const Character& fighter, short sequence) {
    return !fighter.sequence_time && !fighter.frame_time && !fighter.frame &&
           fighter.sequence == sequence;
}

__forceinline bool EnteredFrame(const Character& fighter, short frame) {
    return !fighter.frame_time && fighter.frame == frame;
}

__forceinline void GuardEffect(CharacterEx& fighter, int standing_x, int standing,
                               int crouching_x, int crouching, int airborne_x, int airborne) {
    if (fighter.action > Character::kLastHit && fighter.action < 159 &&
        !fighter.guard_effect_active) {
        fighter.guard_effect_active = 1;
        if (fighter.action > Character::kLastHit && fighter.action < 154) {
            fighter.Spawn(998, fighter.position.x + standing_x * fighter.direction,
                          fighter.position.y + standing, fighter.direction, 1, 0, 0);
        }
        if (fighter.action > 153 && fighter.action < 158) {
            fighter.Spawn(998, fighter.position.x + crouching_x * fighter.direction,
                          fighter.position.y + crouching, fighter.direction, 1, 0, 0);
        }
        if (fighter.action == Character::kAirGuardAction) {
            fighter.Spawn(998, fighter.position.x + airborne_x * fighter.direction,
                          fighter.position.y + airborne, fighter.direction, 1, 0, 0);
        }
    }
}

__forceinline void GuardEffect(CharacterEx& fighter, int offset, int standing,
                               int crouching, int airborne) {
    GuardEffect(fighter, offset, standing, offset, crouching, offset, airborne);
}

__forceinline void FaceAfterWakeup(Character& fighter) {
    if (fighter.position.x > fighter.opponent->position.x) {
        fighter.direction = -1;
    }
    if (fighter.position.x < fighter.opponent->position.x) {
        fighter.direction = 1;
    }
}

// Keep a slide until it crosses zero. A step landing exactly on zero keeps
// the flag until the idle action checks it on the next tick.
__forceinline void BrakeOnGround(Character& fighter) {
    if (!fighter.preserve_speed) {
        fighter.Stop();
    } else {
        if (fighter.speed.x > 0) {
            fighter.speed.x -= 0.5f;
            if (fighter.speed.x < 0) {
                fighter.Stop();
                fighter.preserve_speed = false;
            }
        }
        if (fighter.speed.x < 0) {
            fighter.speed.x += 0.5f;
            if (fighter.speed.x > 0) {
                fighter.Stop();
                fighter.preserve_speed = false;
            }
        }
    }
}

__forceinline void Land(CharacterEx& fighter) {
    fighter.SetAction(Character::kLand);
    fighter.position.y = fighter.GroundHeight();
    fighter.Stop();
}

__forceinline void Jump(CharacterEx& fighter, float x, float y, float gravity) {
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
        fighter.SetHorizontalSpeed(x);
        fighter.speed.y = y;
        fighter.gravity.y = gravity;
        fighter.preserve_speed = false;
    }
}

// Story opponents return to their scripted idle with three ticks of protection.
__forceinline bool FinishWakeup(Character& fighter, short stance = Character::kIdle) {
    if (fighter.Advance()) {
        if (fighter.control_mode == Character::kStoryOpponent) {
            fighter.SetAction(Character::kStoryIdle);
            fighter.strike_immunity = 3;
            fighter.projectile_immunity = 3;
            return true;
        }
        fighter.SetAction(stance);
        if (fighter.input.vertical > 0) {
            fighter.SetAction(Character::kStartCrouch);
        }
    }
    return false;
}

__forceinline void WakeupRoll(CharacterEx& fighter, float x, float y, float gravity) {
    if (fighter.sequence == 0 || fighter.sequence == 3) {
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
        fighter.speed.y = y;
        fighter.speed.x = x;
        fighter.gravity.y = gravity;
    }
}

// The movement dust uses the full unsigned random value. VC8 evaluates the
// vertical offset first, then the horizontal offset.
__forceinline void DashDust(Character& fighter, bool back) {
    if (fighter.sequence_time % 5 == 0) {
        fighter.CreateEffect(124, fighter.position.x + 50 - RandomU32() % 100,
                             fighter.position.y + RandomU32() % 200,
                             back ? -fighter.direction : fighter.direction, 1);
    }
}

__forceinline void DashBurst(Character& fighter, int offset, int height) {
    fighter.CreateEffect(125, fighter.position.x + offset * fighter.direction,
                         fighter.position.y + height, fighter.direction, 1);
    fighter.CreateEffect(126, fighter.position.x, fighter.position.y + height,
                         fighter.direction, 1);
    fighter.PlayCommonSound(31);
}

__forceinline void BackDashBurst(Character& fighter, int height) {
    fighter.CreateEffect(125, fighter.position.x, fighter.position.y + height,
                         -fighter.direction, 1);
    fighter.CreateEffect(126, fighter.position.x, fighter.position.y + height,
                         -fighter.direction, 1);
    fighter.PlayCommonSound(31);
}

__forceinline bool EndAirDash(CharacterEx& fighter) {
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding()) {
        fighter.Stop();
        fighter.position.y = fighter.GroundHeight();
        fighter.SetAction(Character::kLand);
        return true;
    }
    return false;
}

// Apply after the action has handled landing. The takeoff impulse replaces
// any vertical speed left by a preceding animation.
__forceinline void HighJump(CharacterEx& fighter, float x, float y, float gravity,
                            bool change_at_apex = true) {
    if (fighter.IsGrounded() || fighter.speed.y > 0) {
        fighter.graze_time = 2;
    }
    if (fighter.sequence > 0) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.speed.y < -20) {
            fighter.speed.y = -20;
        }
    }
    if (change_at_apex && fighter.sequence == 1 && fighter.speed.y < 4) {
        fighter.SetSequence(2);
    }
    fighter.Advance();
    if (EnteredSequence(fighter, 1)) {
        fighter.SetHorizontalSpeed(x);
        fighter.speed.y = y;
        fighter.gravity.y = gravity;
        fighter.preserve_speed = false;
        fighter.CreateEffect(63, fighter.position.x, fighter.position.y, fighter.direction, 1);
    }
}

// A side jump and a guard escape can have the same launch parameters.
// Keep the action IDs separate in the switch so VC8 folds their entries.
__forceinline void HighJumpOrLand(CharacterEx& fighter, float x, float y, float gravity) {
    if (fighter.sequence == 0) {
        fighter.CheckLedge();
    }
    if (fighter.IsLanding()) {
        Land(fighter);
        return;
    }
    HighJump(fighter, x, y, gravity);
}

__forceinline bool InterruptGroundAttack(CharacterEx& fighter, bool variant) {
    fighter.CheckLedge();
    return fighter.CheckAttackTransition(variant);
}

__forceinline void BrakeForward(Character& fighter, float step) {
    fighter.speed.x -= step;
    if (fighter.speed.x < 0) {
        fighter.speed.x = 0;
    }
}

__forceinline void BrakeSlide(Character& fighter, float step) {
    fighter.speed.x -= step;
    if (fighter.speed.x < 0) {
        fighter.speed.x = 0;
        fighter.preserve_speed = false;
    }
}

__forceinline void AdvanceOrIdle(Character& fighter) {
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
    }
}

__forceinline void AdvanceOrFall(Character& fighter) {
    if (fighter.Advance()) {
        fighter.SetAction(Character::kFalling);
    }
}

__forceinline void SkillFlash(CharacterEx& fighter, char layer) {
    fighter.CreateEffect(127, fighter.position.x, fighter.position.y, fighter.direction, layer);
}

__forceinline void RenewContact(CharacterEx& fighter) {
    if (fighter.collision != AttackObject::kNoContact && ++fighter.action_data[0] > 5) {
        fighter.collision = AttackObject::kNoContact;
        fighter.action_data[0] = 0;
    }
}

__forceinline void UpdateRushContact(CharacterEx& fighter, float speed) {
    RenewContact(fighter);
    if (fighter.sequence == 1) {
        if (fighter.sequence_time == 0) {
            fighter.speed.x = speed;
        }
        if (fighter.sequence_time % 8 == 0) {
            fighter.PlayCommonSound(27);
        }
        // The active rush advances the contact timer twice per tick.
        RenewContact(fighter);
        if (fighter.sequence_time > 30) {
            fighter.NextSequence();
            fighter.speed.y = 6;
            fighter.speed.x *= 0.5f;
        }
    }
}

__forceinline void AirRush(CharacterEx& fighter, float speed) {
    UpdateRushContact(fighter, speed);
    if (fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.position.y + fighter.speed.y <= fighter.GroundHeight()) {
            fighter.speed.y = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.SetAction(Character::kFalling);
            return;
        }
    }
    AdvanceOrFall(fighter);
}

} // namespace action_update
