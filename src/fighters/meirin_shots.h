#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/meirin.h"
#include "fighters/meirin_update.h"

// The fan computes each speed through the out-of-line VC8 CRT function.
// The inline overload in <math.h> generates a different instruction sequence.
extern "C" float __cdecl fabsf(float);

namespace meirin_update {

using namespace action_update;

__forceinline void FinishLightShot(Meirin& fighter) {
    fighter.SpendSpirit(200, 45);
    fighter.GainCardGauge(30);
}

__forceinline void FinishHeavyShot(Meirin& fighter) {
    fighter.PlayCharacterSound(4);
    fighter.SpendSpirit(200, 60);
    fighter.GainCardGauge(50);
}

__forceinline bool LandDuringShot(Meirin& fighter) {
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding() && fighter.sequence < 2) {
        fighter.SetSequence(2);
        fighter.air_moves = 0;
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return true;
    }
    return false;
}

__forceinline void AdvanceAirShot(Meirin& fighter) {
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.SetAction(Character::kFalling);
    }
}

__forceinline void FireLightShot(Meirin& fighter, bool air, bool charged) {
    fighter.PlayCharacterSound(charged ? 1 : 0);
    float parameters[] = {air ? 15.0f : 0.0f, 0, charged ? 1.0f : 0.0f};
    fighter.Spawn(800, fighter.position.x + fighter.direction * (air ? 79 : 105),
                  fighter.position.y + (air ? 121 : 93), fighter.direction, 1, parameters, 3);
    if (air) {
        fighter.speed.y = 8;
        fighter.speed.x = -6;
        fighter.gravity.y = 0.75f;
    }
    FinishLightShot(fighter);
}

__forceinline void LightShot(Meirin& fighter, bool air) {
    if (!air || fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    CheckCharge(fighter, 1);
    if (air) {
        if (LandDuringShot(fighter)) {
            return;
        }
        AdvanceAirShot(fighter);
    } else {
        AdvanceOrIdle(fighter);
        if (EnteredSequence(fighter, 1)) {
            fighter.SetAction(Character::kIdle);
        }
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 3) && fighter.charging) {
            fighter.CreateEffect(62, fighter.position.x - fighter.direction * (air ? 23 : 30),
                                 fighter.position.y + (air ? 161 : 133), fighter.direction, 1);
            fighter.NextSequence();
            return;
        }
        if (EnteredFrame(fighter, 4)) {
            FireLightShot(fighter, air, false);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 2)) {
        FireLightShot(fighter, air, true);
    }
}

__forceinline void FanShot(Meirin& fighter, float maximum, float minimum, float height) {
    fighter.TrackOpponent(maximum, minimum);
    for (float i = 0; i < 7; ++i) {
        float parameters[] = {fighter.aim_angle + (30 - i * 10), 23 - fabsf(i - 3) * 2, i};
        fighter.Spawn(801, fighter.position.x + fighter.direction * (Cos(-parameters[0]) * 100),
                      fighter.position.y + height + Sin(-parameters[0]) * 100,
                      fighter.direction, 1, parameters, 3);
    }
    fighter.PlayCharacterSound(2);
    FinishLightShot(fighter);
}

__forceinline void AirFanShot(Meirin& fighter, float maximum, float minimum) {
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.sequence == 0) {
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(1);
            return;
        }
    }
    if (fighter.sequence == 1) {
        fighter.CheckLedge();
    }
    CheckCharge(fighter, 1);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
    }
    if (EnteredFrame(fighter, 5)) {
        FanShot(fighter, maximum, minimum, 140);
    }
    if (EnteredFrame(fighter, 9)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void GroundImpact(Meirin& fighter, float brake) {
    fighter.CheckLedge();
    BrakeForward(fighter, brake);
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && EnteredFrame(fighter, 4)) {
        fighter.PlayCharacterSound(15);
        fighter.ShakeCamera(5);
        fighter.CreateEffect(58, fighter.position.x + fighter.direction * 72,
                             fighter.position.y, fighter.direction, -1);
    }
}

__forceinline bool BeginHeavyShot(Meirin& fighter, bool air) {
    if (!air || fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    if (air && LandDuringShot(fighter)) {
        return false;
    }
    CheckCharge(fighter, 2);
    if (air) {
        AdvanceAirShot(fighter);
    } else {
        AdvanceOrIdle(fighter);
        if (EnteredSequence(fighter, 1)) {
            fighter.SetAction(Character::kIdle);
        }
    }
    return true;
}

__forceinline void ChargeHeavyShot(Meirin& fighter, int x, int y) {
    fighter.NextSequence();
    fighter.CreateEffect(62, fighter.position.x + fighter.direction * x, fighter.position.y + y,
                         fighter.direction, 1);
}

__forceinline void RingShot(Meirin& fighter, float angle, float speed, float pattern, bool high) {
    float parameters[] = {angle, speed, pattern};
    if (high) {
        fighter.Spawn(805, fighter.position.x, fighter.position.y + 60, fighter.direction, 1,
                      parameters, 3);
    } else {
        fighter.Spawn(805, fighter.position.x, fighter.position.y, fighter.direction, 1,
                      parameters, 3);
    }
    FinishHeavyShot(fighter);
}

__forceinline void AimedShot(Meirin& fighter, bool charged) {
    fighter.GainCardGauge(50);
    fighter.TrackOpponent(10, -10);
    fighter.PlayCharacterSound(5);
    fighter.SpendSpirit(200, 60);
    float parameters[] = {fighter.aim_angle, charged ? 17.5f : 10.0f, 0, charged ? 2.0f : 1.0f};
    fighter.Spawn(806, fighter.position.x + fighter.direction * 123, fighter.position.y + 105,
                  fighter.direction, 1, parameters, 4);
}

__forceinline void ForwardShot(Meirin& fighter, bool air) {
    if (!BeginHeavyShot(fighter, air)) {
        return;
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 2) && fighter.charging) {
            ChargeHeavyShot(fighter, 20, 111);
            return;
        }
        if (EnteredFrame(fighter, 4)) {
            AimedShot(fighter, false);
        }
        if (air && EnteredFrame(fighter, 13)) {
            fighter.gravity.y = 0.5f;
        }
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 8)) {
            AimedShot(fighter, true);
        }
        if (air && EnteredFrame(fighter, 18)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void RisingShot(Meirin& fighter) {
    if (fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.sequence == 1 && fighter.frame < 9 && fighter.speed.y < 2) {
            fighter.speed.y = 2;
        }
        if (fighter.IsLanding() && fighter.sequence < 3) {
            fighter.SetSequence(3);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    CheckCharge(fighter, 2);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = 10;
        fighter.speed.y = 15;
        fighter.gravity.y = 0.75f;
    }
    if (fighter.sequence == 1) {
        fighter.speed.x -= 0.5f;
        if (fighter.speed.x < 2) {
            fighter.speed.x = 2;
        }
        if (EnteredFrame(fighter, 2)) {
            RingShot(fighter, -30, 16, 3, true);
        }
    }
}

} // namespace meirin_update
