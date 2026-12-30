#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"

// Namazu copies parts of Yuyuko's normal attacks and butterfly volleys.
// The shared actions read only the common fighter state.
namespace butterfly_update {

using namespace action_update;

__forceinline void AttackEffect(CharacterEx& fighter, float pose) {
    float args[3] = { 0, 0, pose };
    fighter.Spawn(848, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
}

__forceinline void HoldAttack(CharacterEx& fighter) {
    if (!fighter.input.buttons[0]) {
        fighter.charging = false;
    }
}

// The extra butterfly reuses the last angle and selects a different pose.
__forceinline void ButterflyFan(CharacterEx& fighter, int spread, bool extra_shot, int& i) {
    fighter.collision = AttackObject::kHitContact;
    fighter.GainCardGauge(10);
    float args[3];
    for (i = 0; i < 5; ++i) {
        args[0] = static_cast<float>(fighter.action_data[2] +
                  5 * (fighter.action_data[1] + spread) * i) -
                  10 * (fighter.action_data[1] + spread);
        args[1] = 1;
        args[2] = static_cast<float>(fighter.action_data[1]);
        fighter.Spawn(800, fighter.position.x + fighter.direction * 60,
                      fighter.position.y + 160, fighter.direction, 1, args, 3);
    }
    if (extra_shot) {
        args[2] = static_cast<float>(fighter.action_data[1]) + 16;
        fighter.Spawn(800, fighter.position.x + fighter.direction * 60,
                      fighter.position.y + 160, fighter.direction, 1, args, 3);
    }
    fighter.PlayCharacterSound(1);
    ++fighter.action_data[1];
}

__forceinline void ButterflyFan(CharacterEx& fighter, int spread, bool extra_shot) {
    int i;
    ButterflyFan(fighter, spread, extra_shot, i);
}

// Store a signed angle before limiting the fan trajectory.
__forceinline void AimFan(CharacterEx& fighter, short first_tick = 1) {
    fighter.action_data[2] = -static_cast<short>(Atan2(
        fighter.opponent->position.y - fighter.position.y,
        (fighter.opponent->position.x - fighter.position.x) * fighter.direction));
    if (fighter.action_data[2] < -20) {
        fighter.action_data[2] = -20;
    }
    if (fighter.action_data[2] > 20) {
        fighter.action_data[2] = 20;
    }
    fighter.action_data[0] = first_tick;
    fighter.SpendSpirit(200, 45);
}

__forceinline bool CheckShotLanding(CharacterEx& fighter) {
    if (fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    if (!fighter.input.buttons[1]) {
        fighter.charging = false;
    }
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding() && fighter.sequence < 2) {
        fighter.action_data[0] = 0;
        fighter.SetSequence(2);
        fighter.air_moves = 0;
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return true;
    }
    return false;
}

__forceinline void FanAttack(CharacterEx& fighter) {
    if (CheckShotLanding(fighter)) {
        return;
    }
    if (fighter.action_data[0] > 0) {
        ++fighter.action_data[0];
        if (!fighter.sequence) {
            if (fighter.action_data[0] % 10 == 1 && fighter.action_data[1] < 3) {
                ButterflyFan(fighter, 3, true);
            }
        } else {
            if (fighter.action_data[0] % 10 == 1 && fighter.action_data[1] < 4) {
                ButterflyFan(fighter, 2, true);
            }
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1) || EnteredSequence(fighter, 2)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 5) && fighter.charging) {
            fighter.CreateEffect(62, fighter.position.x, fighter.position.y + 150,
                                 fighter.direction, 1);
            fighter.NextSequence();
        }
        if (EnteredFrame(fighter, 6)) {
            AimFan(fighter);
        }
        if (EnteredFrame(fighter, 14)) {
            fighter.gravity.y = 0.6f;
        }
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 2)) {
            AimFan(fighter);
        }
        if (EnteredFrame(fighter, 12)) {
            fighter.gravity.y = 0.6f;
        }
    }
}

__forceinline void RisingButterflies(CharacterEx& fighter) {
    float args[3];
    for (int speed = 0; speed < 30; speed += 10) {
        args[0] = static_cast<float>(-20 * fighter.action_data[2]);
        args[1] = static_cast<float>(speed) + 10;
        args[2] = static_cast<float>(fighter.action_data[2]) + 12;
        fighter.Spawn(800, fighter.position.x,
                      fighter.position.y +
                          Sin(static_cast<float>(20 * fighter.action_data[2])) * 150 + 50,
                      fighter.direction, 1, args, 3);
    }
    for (short i = 0; i < 4; ++i) {
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(50) * 0.1f + 5;
        args[2] = static_cast<float>(fighter.action_data[2]) + 4;
        fighter.Spawn(800, fighter.position.x,
                      fighter.position.y +
                          Sin(static_cast<float>(20 * fighter.action_data[2])) * 150 + 50,
                      fighter.direction, 1, args, 3);
    }
    ++fighter.action_data[2];
}

__forceinline void HoldHeavy(CharacterEx& fighter) {
    if (!fighter.input.buttons[2]) {
        fighter.charging = false;
    }
}

__forceinline bool LandHeavy(CharacterEx& fighter) {
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding() && fighter.sequence < 2) {
        fighter.SetSequence(2);
        fighter.gravity.y = 0;
        fighter.air_moves = 0;
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return true;
    }
    return false;
}

__forceinline void StartArc(CharacterEx& fighter, bool reverse) {
    fighter.action_data[0] = 1;
    fighter.SpendSpirit(200, 60);
    if (reverse) {
        fighter.GainCardGauge(30);
    }
}

__forceinline void FireHeavy(CharacterEx& fighter, bool flash) {
    fighter.GainCardGauge(50);
    fighter.PlayCharacterSound(3);
    fighter.collision = AttackObject::kHitContact;
    fighter.SpendSpirit(200, 60);
    float args[3] = { 0, 15, 3 };
    fighter.Spawn(801, fighter.position.x + fighter.direction * 120,
                  fighter.position.y + 150, fighter.direction, 1, args, 3);
    if (flash) {
        args[0] = 0;
        args[1] = 0;
        args[2] = 0;
        fighter.Spawn(801, fighter.position.x + fighter.direction * 120,
                      fighter.position.y + 150, fighter.direction, 1, args, 3);
    }
}

__forceinline void HeavyShot(CharacterEx& fighter, bool air) {
    if (!air || fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    HoldHeavy(fighter);
    if (air && LandHeavy(fighter)) {
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(air ? Character::kFalling : Character::kIdle);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 6)) {
            FireHeavy(fighter, true);
        }
        if (air && EnteredFrame(fighter, 15)) {
            fighter.gravity.y = 0.5f;
        }
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 4)) {
            FireHeavy(fighter, false);
        }
        if (air && EnteredFrame(fighter, 13)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void EmitCircle(CharacterEx& fighter) {
    for (float i = 0; i < 6; ++i) {
        float args[3] = { i * 60, 6, 1 };
        fighter.Spawn(801, fighter.position.x + Cos(-args[0]) * 100 * fighter.direction,
                      fighter.position.y + Sin(args[0]) * 100 + 100, fighter.direction, 1, args, 3);
        args[0] = 0;
        args[1] = 0;
        args[2] = 0;
        fighter.Spawn(801, fighter.position.x + Cos(-args[0]) * 100 * fighter.direction,
                      fighter.position.y + Sin(args[0]) * 100 + 100, fighter.direction, 1, args, 3);
    }
    fighter.speed.y *= 0.25f;
    fighter.SpendSpirit(200, 60);
    fighter.GainCardGauge(30);
    fighter.PlayCharacterSound(3);
    fighter.gravity.y = 0;
    fighter.collision = AttackObject::kHitContact;
}

__forceinline void StartGroundAttack(CharacterEx& fighter) {
    if (fighter.preserve_speed) {
        BrakeSlide(fighter, 0.5f);
    }
}

__forceinline void StartLowAttack(CharacterEx& fighter) {
    if (fighter.preserve_speed > 0) {
        BrakeSlide(fighter, 0.6f);
    }
}

__forceinline void ChargeFlash(CharacterEx& fighter, int behind, int height) {
    fighter.NextSequence();
    fighter.CreateEffect(62, fighter.position.x - fighter.direction * behind,
                         fighter.position.y + height, fighter.direction, 1);
}

__forceinline void AdvanceLow(CharacterEx& fighter) {
    if (fighter.Advance()) {
        fighter.SetAction(Character::kCrouching);
    }
}

__forceinline bool AirAttack(CharacterEx& fighter) {
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding()) {
        Land(fighter);
        return false;
    }
    AdvanceOrFall(fighter);
    return true;
}

__forceinline void SlidingStrike(CharacterEx& fighter) {
    if (InterruptGroundAttack(fighter, false)) {
        return;
    }
    StartGroundAttack(fighter);
    if (fighter.frame >= 5) {
        BrakeForward(fighter, 0.15f);
    }
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 2)) {
        fighter.speed.x = 4;
        fighter.preserve_speed = false;
        AttackEffect(fighter, 3);
    }
    if (EnteredFrame(fighter, 3)) {
        fighter.PlayCharacterSound(0);
        fighter.preserve_speed = false;
    }
}

} // namespace butterfly_update
