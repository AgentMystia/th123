#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/remilia.h"

namespace remilia_update {

using namespace action_update;

__forceinline void ChargeLightShot(Remilia& fighter) {
    fighter.CreateEffect(62, fighter.position.x - fighter.direction * 22,
                         fighter.position.y + 96, fighter.direction, 1);
    fighter.NextSequence();
}

__forceinline void AimLightShot(Remilia& fighter, float minimum, float maximum, bool airborne) {
    fighter.collision = AttackObject::kHitContact;
    fighter.action_values[2] = -Atan2(fighter.opponent->position.y - fighter.position.y,
        (fighter.opponent->position.x - fighter.position.x) * fighter.direction);
    if (fighter.action_values[2] < minimum) {
        fighter.action_values[2] = minimum;
    }
    if (fighter.action_values[2] > maximum) {
        fighter.action_values[2] = maximum;
    }
    fighter.SpendSpirit(200, 45);
    if (airborne) {
        fighter.speed.x = -4;
        fighter.speed.y = 9;
        fighter.gravity.y = 0.65f;
    }
    fighter.GainCardGauge(30);
    fighter.PlayCharacterSound(0);
}

__forceinline void LightShot(Remilia& fighter, int x, int y, float speed, int spread) {
    float shot[3];
    shot[0] = fighter.action_values[2] - spread + RandomRange(spread * 2);
    shot[1] = speed;
    shot[2] = 0;
    fighter.Spawn(800, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                  fighter.direction, 1, shot, 3);
}

__forceinline bool AdvanceAirShot(Remilia& fighter) {
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
        return true;
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.SetAction(Character::kFalling);
        return true;
    }
    return false;
}

__forceinline void AirLightVolley(Remilia& fighter, bool down, bool charged) {
    AimLightShot(fighter, down ? 35.0f : -5.0f, down ? 45.0f : 5.0f, true);
    for (int i = 0; i < (charged ? 10 : 6); ++i) {
        LightShot(fighter, down ? 37 : 43, down ? 86 : 112, (charged ? 25.0f : 15.0f) + i, 10);
    }
}

__forceinline void BeginHeavyShot(Remilia& fighter) {
    fighter.collision = AttackObject::kHitContact;
    fighter.SpendSpirit(200, 60);
    fighter.GainCardGauge(50);
}

__forceinline void HeavyShot(Remilia& fighter, float angle, float variant) {
    float shot[3] = {angle, 12, variant};
    fighter.Spawn(801, fighter.position.x + 36 * fighter.direction, fighter.position.y + 102,
                  fighter.direction, 1, shot, 3);
    fighter.PlayCharacterSound(1);
}

__forceinline void AirHeavyShot(Remilia& fighter, float variant) {
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 3) && fighter.charging == 1) {
            fighter.CreateEffect(62, fighter.position.x + fighter.direction * 5,
                                 fighter.position.y + 107, fighter.direction, 1);
            fighter.NextSequence();
            return;
        }
        if (EnteredFrame(fighter, 5)) {
            BeginHeavyShot(fighter);
            HeavyShot(fighter, 0, 0);
        }
        if (EnteredFrame(fighter, 12)) {
            fighter.gravity.y = 0.5f;
        }
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 3)) {
            BeginHeavyShot(fighter);
            HeavyShot(fighter, 0, variant);
        }
        if (EnteredFrame(fighter, 5)) {
            HeavyShot(fighter, 20, variant);
        }
        if (EnteredFrame(fighter, 7)) {
            HeavyShot(fighter, -20, variant);
        }
        if (EnteredFrame(fighter, 10)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void DownwardVolley(Remilia& fighter, bool charged) {
    fighter.PlayCharacterSound(1);
    fighter.speed.x = -4;
    fighter.speed.y = 8;
    fighter.gravity.y = 0.5f;
    float shot[3] = {60, charged ? 12.0f : 17.5f, charged ? 2.0f : 0.0f};
    BeginHeavyShot(fighter);
    fighter.Spawn(801, fighter.position.x + fighter.direction * 30, fighter.position.y + 60,
                  fighter.direction, 1, shot, 3);
    if (charged) {
        shot[0] = 80;
        shot[1] = 12;
        shot[2] = 2;
        fighter.Spawn(801, fighter.position.x + fighter.direction * 30, fighter.position.y + 60,
                      fighter.direction, 1, shot, 3);
        shot[0] = 40;
        shot[1] = 12;
        shot[2] = 2;
        fighter.Spawn(801, fighter.position.x + fighter.direction * 30, fighter.position.y + 60,
                      fighter.direction, 1, shot, 3);
    }
}

} // namespace remilia_update
