#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/butterfly_skills.h"
#include "fighters/namazu.h"

namespace namazu_update {

using namespace action_update;
using namespace butterfly_update;

__forceinline void Spread(Namazu& fighter, float* args, bool high, int count) {
    for (int i = 0; i < count; ++i) {
        args[0] = (high ? -110.0f : -20.0f) - i * 10;
        fighter.Spawn(810, fighter.position.x + fighter.direction * 38,
                      fighter.position.y + 177, fighter.direction, 1, args, 3);
    }
}

__forceinline void ButterflySpread(Namazu& fighter, bool high) {
    float args[3];
    args[1] = 6;
    args[2] = 12;
    if (fighter.skill_levels[0] >= 4) {
        Spread(fighter, args, high, 6);
    } else if (fighter.skill_levels[0] >= 1) {
        Spread(fighter, args, high, 5);
    } else {
        Spread(fighter, args, high, 4);
    }
    UseSkill(fighter, 10);
}

__forceinline void Butterflies(Namazu& fighter, bool high, bool air, bool single) {
    if (!air || fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    fighter.skill_index = single ? 4 : 0;
    if (air) {
        if (fighter.sequence < 2) {
            fighter.speed.y -= fighter.gravity.y;
        }
        if (!fighter.sequence && fighter.frame >= 11 && fighter.IsLanding()) {
            fighter.SetSequence(2);
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            return;
        }
        if (fighter.sequence == 1 && fighter.frame >= 11 && fighter.IsLanding()) {
            fighter.SetSequence(2);
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1) || (air && EnteredSequence(fighter, 2))) {
        fighter.SetAction(air ? Character::kFalling : Character::kIdle);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 4)) {
            if (single) {
                float args[3];
                args[1] = 6;
                args[2] = 12;
                args[0] = high ? -45.0f : -60.0f;
                fighter.Spawn(811, fighter.position.x + fighter.direction * 38,
                              fighter.position.y + 177, fighter.direction, 1, args, 3);
                UseSkill(fighter, 6);
            } else {
                ButterflySpread(fighter, high);
            }
        }
        if (air && EnteredFrame(fighter, 11)) {
            fighter.gravity.y = 0.4f;
        }
    }
}

__forceinline void Spiral(Namazu& fighter, bool heavy, bool air) {
    if (!air || fighter.sequence == 1) {
        fighter.CheckLedge();
    }
    if (air && !fighter.sequence) {
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.NextSequence();
            fighter.action_data[0] = 0;
        }
    }
    fighter.skill_index = 8;
    if (fighter.action_data[0] == 1) {
        if (fighter.action_values[1] < (heavy ? 30 : 16)) {
            float args[4];
            args[0] = 80 - fighter.action_values[1] * 9;
            args[1] = Sin(fighter.action_values[1] * (heavy ? 10 : 12)) * (heavy ? 20 : 16) + 2;
            args[2] = 0;
            args[3] = fighter.action_values[1];
            fighter.Spawn(812, fighter.position.x +
                          (Cos(-args[0]) * 100 + (fighter.action_values[1] * 5 - 85)) *
                          fighter.direction, fighter.position.y + 120 + Sin(-args[0]) * 40,
                          fighter.direction, 1, args, 4);
        }
        ++fighter.action_values[1];
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(air ? Character::kFalling : Character::kIdle);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 3)) {
            UseSkill(fighter, 10);
            fighter.action_data[0] = 1;
        }
        if (air && EnteredFrame(fighter, 11)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void SpiritWave(Namazu& fighter, int step, bool air) {
    if (!air || fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 1;
    if (air && fighter.sequence <= 1) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(2);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1) || (air && EnteredSequence(fighter, 2))) {
        fighter.SetAction(air ? Character::kFalling : Character::kIdle);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 6)) {
            fighter.collision = AttackObject::kHitContact;
            float args[3] = {0, 0, 0};
            fighter.Spawn(815, fighter.position.x + fighter.direction * 95,
                          fighter.position.y + 150, fighter.direction, 1, args, 3);
            args[2] = 1;
            for (int i = 0; i < step * 5; i += step) {
                args[0] = static_cast<float>(i) - step * 2;
                fighter.Spawn(815, fighter.position.x + fighter.direction * 95,
                              fighter.position.y + 150, fighter.direction, 1, args, 3);
            }
            if (air || step == 8) {
                fighter.PlayCharacterSound(12);
                fighter.GainCardGauge(50);
            } else {
                fighter.GainCardGauge(50);
                fighter.PlayCharacterSound(12);
            }
            fighter.SpendSpirit(200, 120);
        }
        if (air && EnteredFrame(fighter, 17)) {
            fighter.gravity.y = 0.4f;
        }
    }
}

__forceinline void SpiritColumn(Namazu& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 5;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 6)) {
        fighter.collision = AttackObject::kHitContact;
        float args[3] = {0, 20, 12};
        fighter.Spawn(816, fighter.position.x + fighter.direction * 95,
                      fighter.position.y + 145, fighter.direction, 1, args, 3);
        args[2] = 1;
        fighter.PlayCharacterSound(16);
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 120);
    }
}

__forceinline void ButterflyDash(Namazu& fighter, bool heavy) {
    fighter.CheckLedge();
    fighter.skill_index = 3;
    HoldLight(fighter);
    if (fighter.sequence == 1) {
        fighter.speed.x -= 0.5f;
        if (fighter.speed.x < (heavy ? 11 : 9)) {
            fighter.speed.x = heavy ? 11.0f : 9.0f;
        }
        if (fighter.sequence_time >= (heavy ? 40 : 25) ||
            (fighter.opponent->position.x - fighter.position.x) * fighter.direction <= 120) {
            fighter.NextSequence();
            return;
        }
        if (!(fighter.sequence_time % 2)) {
            DashButterfly(fighter);
        }
    }
    if (fighter.sequence == 2) {
        StopDash(fighter, 4);
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = 15;
        if (heavy) {
            fighter.PlayCharacterSound(14);
        }
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        if (!heavy) {
            fighter.PlayCharacterSound(14);
        }
        SkillFlash(fighter, -1);
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        fighter.PlayCharacterSound(11);
    }
}

__forceinline void SpawnPetal(Namazu& fighter, int x, int y) {
    float args[3];
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = 0;
    args[2] = 0;
    if (x >= 0) {
        fighter.Spawn(826, fighter.position.x + fighter.direction * x,
                      fighter.position.y + y, fighter.direction, 1, args, 3);
    } else {
        fighter.Spawn(826, fighter.position.x - fighter.direction * -x,
                      fighter.position.y + y, fighter.direction, 1, args, 3);
    }
}

__forceinline void PetalWheel(Namazu& fighter) {
    if (fighter.frame >= 7) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 7;
    fighter.speed.x += 0.5f;
    if (fighter.speed.x > 0) {
        fighter.speed.x = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 1)) {
        fighter.speed.x = -20;
    }
    if (EnteredFrame(fighter, 2)) {
        fighter.PlayCharacterSound(17);
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        SpawnPetal(fighter, 45, 26);
    }
    if (EnteredFrame(fighter, 3)) {
        SpawnPetal(fighter, 58, 217);
    }
    if (EnteredFrame(fighter, 4)) {
        SpawnPetal(fighter, 5, 266);
    }
    if (EnteredFrame(fighter, 5)) {
        SpawnPetal(fighter, -64, 234);
    }
    if (EnteredFrame(fighter, 6)) {
        SpawnPetal(fighter, -90, 132);
    }
}

} // namespace namazu_update
