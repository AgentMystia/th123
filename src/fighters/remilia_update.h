#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/remilia.h"

namespace remilia_update {

using namespace action_update;

__forceinline void CheckCharge(Remilia& fighter, int button) {
    if (!fighter.input.buttons[button]) {
        fighter.charging = 0;
    }
}

__forceinline void Wakeup(Remilia& fighter, float horizontal_speed) {
    if (fighter.sequence == 0 || fighter.sequence == 3) {
        fighter.CheckLedge();
    } else {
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
        fighter.speed.y = 8;
        fighter.speed.x = horizontal_speed;
        fighter.gravity.y = 0.75f;
    }
}

__forceinline void GroundDash(Remilia& fighter, bool back) {
    if (fighter.sequence == 0 || fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.SetSequence(3);
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    if (fighter.sequence == 3) {
        if (back) {
            fighter.speed.x += 4;
            if (fighter.speed.x > 0) {
                fighter.speed.x = 0;
            }
        } else {
            fighter.speed.x -= 2;
            if (fighter.speed.x < 0) {
                fighter.speed.x = 0;
            }
        }
    }
    if (fighter.Advance()) {
        fighter.speed.x = 0;
        fighter.SetAction(Character::kIdle);
        if (fighter.input.vertical > 0) {
            fighter.SetAction(Character::kStartCrouch);
        }
    }
    if (EnteredSequence(fighter, 1)) {
        if (!back) {
            fighter.preserve_speed = false;
        }
        fighter.SetHorizontalSpeed(back ? -22.0f : 15.0f);
        fighter.speed.y = back ? 40.0f : 25.0f;
        fighter.gravity.y = back ? 6.0f : 2.5f;
        DashBurst(fighter, 80, 80);
    }
}

__forceinline void ContinueAirDash(Remilia& fighter, bool back, bool escape) {
    AdvanceOrFall(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetHorizontalSpeed(back ? -30.0f : 30.0f);
        fighter.speed.y = back ? 2.0f : -4.0f;
        DashBurst(fighter, 80, 110);
    }
    if (EnteredSequence(fighter, 2)) {
        if (back || escape) {
            fighter.SetHorizontalSpeed(back ? -10.0f : 10.0f);
            fighter.speed.y = back ? 2.0f : -4.0f;
            fighter.gravity.y = 0.5f;
        }
        fighter.TurnKeepingSpeed();
    }
    if (!back && !escape && fighter.sequence == 1 && EnteredFrame(fighter, 2)) {
        fighter.SetHorizontalSpeed(10);
        fighter.speed.y = -4;
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void AirDash(Remilia& fighter, bool back) {
    if (fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
    }
    if (fighter.IsLanding()) {
        fighter.Stop();
        fighter.position.y = fighter.GroundHeight();
        fighter.SetAction(Character::kLand);
        return;
    }
    ContinueAirDash(fighter, back, false);
}

// The slash trail uses its third parameter to select the animation.
__forceinline void SlashTrail(Remilia& fighter, float style) {
    float trail[3] = {0, 0, style};
    fighter.Spawn(848, fighter.position.x, fighter.position.y, fighter.direction, 1, trail, 3);
}

__forceinline void FinishSlash(Remilia& fighter, short strike) {
    if (EnteredFrame(fighter, strike)) {
        fighter.speed.x = 10;
        fighter.PlayCommonSound(27);
        fighter.preserve_speed = false;
    }
    if (fighter.frame >= strike) {
        BrakeForward(fighter, 2);
    }
}

} // namespace remilia_update
