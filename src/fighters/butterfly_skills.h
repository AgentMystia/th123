#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/butterfly_attacks.h"

// Yuyuko and Namazu use the same spirit rings and the same dash particles.
// The dash timing and the upgraded shots still depend on the fighter.
namespace butterfly_update {

using namespace action_update;

__forceinline void UseSkill(CharacterEx& fighter, unsigned int sound) {
    fighter.GainCardGauge(50);
    fighter.SpendSpirit(200, 120);
    fighter.PlayCharacterSound(sound);
}

__forceinline void HoldLight(CharacterEx& fighter) {
    if (!fighter.input.buttons[1]) {
        fighter.charging = false;
    }
}

__forceinline void SpiritRing(CharacterEx& fighter, float pose) {
    fighter.CheckLedge();
    fighter.skill_index = 2;
    HoldLight(fighter);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        UseSkill(fighter, 13);
        fighter.collision = AttackObject::kHitContact;
        for (int i = 0; i < 6; ++i) {
            float args[3] = { static_cast<float>(i * 60), 300, pose };
            // The vertical offset uses the slot minus six.
            fighter.Spawn(820, fighter.position.x + (Cos(i * 60.0f) * 300 + 50) * fighter.direction,
                          fighter.position.y + 170 + Sin(i - 6.0f) * 300,
                          fighter.direction, 1, args, 3);
        }
    }
}

__forceinline void HoldSpirit(CharacterEx& fighter, bool heavy) {
    fighter.CheckLedge();
    fighter.skill_index = 6;
    if (heavy) {
        HoldHeavy(fighter);
    } else {
        HoldLight(fighter);
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        UseSkill(fighter, 18);
        fighter.collision = AttackObject::kHitContact;
        float args[3] = { heavy ? -90.0f : 0.0f, 10, 0 };
        fighter.Spawn(821, fighter.position.x + fighter.direction * 55,
                      fighter.position.y + 180, fighter.direction, 1, args, 3);
    }
    if (fighter.sequence == 1) {
        if ((fighter.sequence_time >= 24 && !fighter.charging) ||
            fighter.sequence_time >= (fighter.skill_levels[6] + 3) * 20) {
            fighter.NextSequence();
        }
    }
}

__forceinline void DashButterfly(CharacterEx& fighter) {
    float args[3];
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = RandomRange(50) * 0.1f + 5;
    args[2] = 1;
    fighter.Spawn(825, fighter.position.x + 50 - RandomRange(100),
                  fighter.position.y + RandomRange(200), fighter.direction, 1, args, 3);
}

__forceinline void StopDash(CharacterEx& fighter, int interval) {
    BrakeForward(fighter, 0.5f);
    if (fighter.frame <= 4 && !(fighter.sequence_time % interval)) {
        float args[3] = { 0, 0, 0 };
        fighter.Spawn(825, fighter.position.x + 56 * fighter.direction,
                      fighter.position.y + 127, fighter.direction, 1, args, 3);
    }
}

__forceinline void SpiritScatter(CharacterEx& fighter) {
    float args[3];
    args[0] = fighter.action_data[2] + 30.0f - RandomU32() % 60;
    args[1] = 15;
    args[2] = static_cast<float>(RandomRange(4));
    fighter.Spawn(808, fighter.position.x + fighter.direction * 44,
                  fighter.position.y + 85, fighter.direction, 1, args, 3);
}

} // namespace butterfly_update
