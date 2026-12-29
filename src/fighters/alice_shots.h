#pragma once

#include "fighters/action_update.h"
#include "fighters/alice.h"

namespace alice_update {

using namespace action_update;

__forceinline bool LightShotLanding(CharacterEx& fighter) {
    if (fighter.sequence == 8) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 3 || fighter.sequence == 7) {
        fighter.speed.y -= fighter.gravity.y;
    }
    return fighter.IsLanding() && fighter.sequence <= 7;
}

__forceinline void LightShot(Alice& fighter, bool fast, bool airborne) {
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        float parameters[] = {-74, fast ? 40.0f : 25.0f, fast ? 0.0f : 7.0f};
        fighter.Spawn(803, fighter.position.x - 74 * fighter.direction, fighter.position.y + 104,
                      fighter.direction, 1, parameters, 3);
        fighter.PlayCharacterSound(2);
        if (!airborne) {
            fighter.collision = AttackObject::kHitContact;
        }
        fighter.SpendSpirit(200, 45);
        if (airborne) {
            fighter.collision = AttackObject::kHitContact;
        }
        fighter.GainCardGauge(30);
    }
}

__forceinline void ThrowDoll(Alice& fighter, float angle, float speed, int x, int y) {
    float parameters[] = {angle, speed, 0};
    fighter.Spawn(805, fighter.position.x + x * fighter.direction, fighter.position.y + y,
                  fighter.direction, 1, parameters, 3);
    fighter.PlayCharacterSound(2);
}

__forceinline bool HeavyShotLanding(Alice& fighter) {
    if (fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    if (!fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
    if (fighter.sequence == 1 && fighter.frame >= 12) {
        fighter.speed.y -= fighter.gravity.y;
    }
    return (!fighter.sequence || (fighter.sequence == 1 && fighter.frame >= 12)) &&
           fighter.IsLanding();
}

__forceinline void BackwardShot(Alice& fighter) {
    fighter.CheckLedge();
    if (!fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 3)) {
        ThrowDoll(fighter, -180, 35, 45, 108);
        fighter.SpendSpirit(200, 60);
        fighter.GainCardGauge(30);
        fighter.collision = AttackObject::kHitContact;
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
}

__forceinline void AlternatingDoll(Alice& fighter, float animation, char layer) {
    float parameters[] = {0, 0, animation};
    fighter.Spawn(849, fighter.position.x + 0, fighter.position.y + 50, fighter.direction,
                  layer, parameters, 3);
    fighter.PlayCommonSound(29);
}

__forceinline void ShotTimer(Alice& fighter, bool fast, bool airborne) {
    if (fighter.sequence == 2 && fighter.sequence_time >= (fast ? 30 : 20)) {
        fighter.NextSequence();
    }
    if (fighter.sequence == 4 && fighter.sequence_time >= 25) {
        fighter.NextSequence();
    }
    if (fighter.sequence == 6 && fighter.sequence_time >= (fast && !airborne ? 45 : 40)) {
        fighter.NextSequence();
    }
}

} // namespace alice_update
