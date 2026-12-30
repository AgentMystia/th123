#pragma once

#include "fighters/action_update.h"

// Yuyuko and Namazu have the same dash speeds, launch frames and dust timing.
namespace butterfly_update {

using namespace action_update;

__forceinline void ForwardDash(CharacterEx& fighter, bool escape) {
    fighter.CheckLedge();
    fighter.preserve_speed = true;
    if (fighter.speed.x > 6) {
        fighter.speed.x -= 0.5f;
        if (fighter.speed.x < 6) {
            fighter.speed.x = 6;
        }
    }
    fighter.Advance();
    if (fighter.sequence == 1) {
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
             fighter.action_data[0] > (escape ? 15 : 5)) || fighter.action_data[0] > 60) {
            fighter.SetAction(Character::kDashStop);
            return;
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetHorizontalSpeed(escape ? 7.5f : 15.0f);
        DashBurst(fighter, 80, 80);
    }
}

__forceinline void BackDash(CharacterEx& fighter) {
    if (fighter.sequence == 0 || fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    if (!fighter.IsGrounded()) {
        DashDust(fighter, true);
    }
    if (fighter.sequence < 4) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(4);
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        fighter.speed.x = 0;
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetHorizontalSpeed(-10);
        fighter.speed.y = 2;
        fighter.gravity.y = 0.2f;
        BackDashBurst(fighter, 80);
    }
}

__forceinline void AirDash(CharacterEx& fighter, bool back, bool escape) {
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding()) {
        fighter.Stop();
        fighter.position.y = fighter.GroundHeight();
        fighter.SetAction(Character::kLand);
        return;
    }
    if (back ? fighter.sequence < (escape ? 3 : 2) :
        (fighter.sequence == 1 || fighter.sequence == 2)) {
        DashDust(fighter, back);
    }
    if (fighter.Advance() && escape) {
        fighter.SetAction(Character::kFalling);
    }
    if (back) {
        if (!fighter.sequence && EnteredFrame(fighter, 1)) {
            fighter.SetHorizontalSpeed(-7.5f);
            fighter.speed.y = 3.5f;
            fighter.gravity.y = 0.45f;
            BackDashBurst(fighter, 120);
        }
        if (fighter.sequence == (escape ? 0 : 1) &&
            EnteredFrame(fighter, escape ? 9 : 2)) {
            fighter.TurnKeepingSpeed();
        }
    } else {
        if (EnteredSequence(fighter, 1)) {
            fighter.action_data[0] = 0;
            fighter.SetHorizontalSpeed(7.5f);
            fighter.speed.y = 3.5f;
            fighter.gravity.y = 0.45f;
            DashBurst(fighter, 80, 110);
        }
        if (fighter.sequence == 2 && EnteredFrame(fighter, 5)) {
            fighter.TurnKeepingSpeed();
        }
    }
}

__forceinline void TakeOff(CharacterEx& fighter, float x, float y, float gravity) {
    if (!fighter.sequence) {
        fighter.CheckLedge();
    }
    if (fighter.IsLanding()) {
        Land(fighter);
        return;
    }
    HighJump(fighter, x, y, gravity);
}

} // namespace butterfly_update
