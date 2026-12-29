#pragma once

#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/sanae.h"
#include "fighters/sanae_update.h"

namespace sanae_update {

using namespace action_update;

__forceinline void SkillCost(Sanae& fighter) {
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
    fighter.collision = AttackObject::kHitContact;
}

__forceinline void Star(Sanae& fighter, float angle) {
    fighter.CheckLedge();
    fighter.skill_index = 0;
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 4)) {
        fighter.PlayCharacterSound(20);
        float parameters[] = {angle, 12.5f, 4};
        fighter.Spawn(810, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1, parameters, 3);
        fighter.collision = AttackObject::kHitContact;
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 8) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= 8) {
        fighter.NextSequence();
        return;
    }
}

__forceinline void TwinWaves(Sanae& fighter, bool large) {
    fighter.CheckLedge();
    fighter.skill_index = 4;
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(3);
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.NextSequence();
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.PlayCharacterSound(21);
        fighter.GainCardGauge(50);
        float parameters[3];
        parameters[0] = 0;
        parameters[1] = large ? 1.5f : 1.1f;
        if (fighter.skill_levels[4] >= 2) {
            parameters[1] = large ? 1.75f : 1.3f;
        }
        if (fighter.skill_levels[4] >= 3) {
            parameters[1] = large ? 2 : 1.5f;
        }
        if (large && fighter.skill_levels[4] >= 4) {
            parameters[1] = 2.2f;
        }
        parameters[2] = 0;
        fighter.Spawn(811, fighter.position.x + 100 * fighter.direction, fighter.position.y,
                      fighter.direction, 1, parameters, 3);
        fighter.Spawn(811, fighter.position.x - 100 * fighter.direction, fighter.position.y,
                      -fighter.direction, 1, parameters, 3);
        fighter.SpendSpirit(200, 120);
    }
}

template<bool air, bool high>
__forceinline bool BeginRain(Sanae& fighter) {
    if (!air || fighter.sequence == 3) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(3);
            return false;
        }
    }
    fighter.skill_index = 8;
    if (!fighter.input.buttons[high ? 2 : 1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kFalling);
        return false;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
    }
    return true;
}

template<bool air, bool high>
__forceinline void EmitRain(Sanae& fighter) {
    if (fighter.sequence_time % 4 == 0 && fighter.action_data[0] < fighter.skill_levels[8] + 6) {
        fighter.PlayCharacterSound(22);
        float parameters[] = {0, 0, 0, air || high ? 15.0f : 10.0f};
        fighter.Spawn(812, fighter.position.x + RandomRange(300) - 150,
                      fighter.position.y + (high ? 500 : 300) + RandomRange(100),
                      fighter.direction, 1, parameters, 4);
        ++fighter.action_data[0];
    }
}

template<bool air, bool high>
__forceinline void Rain(Sanae& fighter) {
    if (!BeginRain<air, high>(fighter)) {
        return;
    }
    if (fighter.sequence == 1) {
        EmitRain<air, high>(fighter);
        if (fighter.sequence_time >= 60 || (fighter.sequence_time >= 10 && !fighter.charging)) {
            if (!high && !air) {
                fighter.NextSequence();
                fighter.PlayCharacterSound(23);
            } else {
                fighter.PlayCharacterSound(23);
                fighter.NextSequence();
            }
            return;
        }
    }
    if (air && fighter.sequence == 2 && EnteredFrame(fighter, 7)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void WindBall(Sanae& fighter, short frame, float angle) {
    fighter.CheckLedge();
    fighter.skill_index = 1;
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, frame)) {
        fighter.PlayCharacterSound(30);
        float parameters[] = {angle, 17.5f, 0};
        fighter.Spawn(815, fighter.position.x - 35 * fighter.direction, fighter.position.y + 196,
                      fighter.direction, 1, parameters, 3);
        SkillCost(fighter);
    }
}

__forceinline void FanShot(Sanae& fighter, float (&parameters)[3]) {
    fighter.Spawn(816, fighter.position.x + fighter.direction * 3, fighter.position.y + 110,
                  fighter.direction, 1, parameters, 3);
}

__forceinline void Fan(Sanae& fighter, bool air) {
    if (!air) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 5;
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 4)) {
            fighter.PlayCharacterSound(35);
            float parameters[] = {45, 15, 0};
            FanShot(fighter, parameters);
            parameters[0] = 20;
            FanShot(fighter, parameters);
            parameters[0] = -45;
            FanShot(fighter, parameters);
            parameters[0] = -20;
            FanShot(fighter, parameters);
            if (fighter.owner->skill_levels[5] >= 3) {
                parameters[0] = -90;
                FanShot(fighter, parameters);
                parameters[0] = 90;
                FanShot(fighter, parameters);
            }
            SkillCost(fighter);
        }
        if (air && EnteredFrame(fighter, 8)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void WindField(Sanae& fighter, float mode) {
    fighter.CheckLedge();
    fighter.skill_index = 9;
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 4)) {
        fighter.PlayCharacterSound(36);
        float parameters[] = {4, 7.5f, 0, mode};
        fighter.Spawn(817, fighter.position.x + fighter.direction * 15, fighter.position.y + 150,
                      fighter.direction, 1, parameters, 4);
        SkillCost(fighter);
    }
}

// The two assisted rushes share startup but hold different speeds and
// durations. Airborne recovery restores gravity instead of halving speed.
template<bool air, bool fast>
__forceinline void Rush(Sanae& fighter) {
    if (!air) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 2;
    if (air) {
        if (fighter.sequence == 2 || fighter.sequence == 3) {
            fighter.speed.y -= fighter.gravity.y;
            if (fighter.IsLanding()) {
                fighter.SetSequence(4);
                fighter.speed.y = 0;
                fighter.gravity.y = 0;
                return;
            }
        }
        if (fighter.sequence == 4) {
            BrakeForward(fighter, 0.5f);
        }
    }
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 3) && fighter.airborne) {
        fighter.SetAction(Character::kFalling);
    }
    if (air && !fast && EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kFalling);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 3)) {
            fighter.PlayCharacterSound(40);
            float parameters[] = {0, 0, fast ? 4.0f : 0.0f};
            fighter.Spawn(820,
                          fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                          fighter.position.y - fighter.attack_frame->effect_y,
                          fighter.direction, -1, parameters, 3);
        }
        if (EnteredFrame(fighter, fast ? 9 : 7)) {
            fighter.PlayCharacterSound(41);
            fighter.GainCardGauge(50);
            fighter.SpendSpirit(200, 120);
            SkillFlash(fighter, -1);
            fighter.speed.x = fast ? 20 : 12.5f;
            if (air) {
                fighter.speed.y = 0;
            }
        }
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= (fast ? 30 : 20)) {
        fighter.NextSequence();
        if (air) {
            fighter.gravity.y = 0.5f;
        } else {
            fighter.speed.x *= 0.5f;
        }
        return;
    }
    if (fighter.sequence == 2) {
        BrakeForward(fighter, air ? 0.25f : 0.5f);
    }
}

// Return immediately after landing. These skills resume on their landing
// sequence during the next tick, unlike the airborne shots.
__forceinline void BeginAssist(CharacterEx& fighter, bool mark_contact) {
    fighter.PlayCharacterSound(mark_contact ? 40 : 50);
    if (mark_contact) {
        fighter.collision = AttackObject::kHitContact;
    }
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
}

__forceinline int EruptionOffset(AnimationObjectBase& object) {
    return object.direction * 50;
}

template<bool air, bool alternate>
__forceinline void Eruption(Sanae& fighter) {
    if (air) {
        if (LandSkill(fighter, 4)) {
            return;
        }
    } else {
        fighter.CheckLedge();
    }
    fighter.skill_index = 6;
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kFalling);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 4)) {
        BeginAssist(fighter, true);
        float parameters[] = {0, 0, 3};
        fighter.Spawn(821, fighter.position.x -
                          (air && alternate ? EruptionOffset(fighter) : fighter.direction * 50),
                      (air && alternate ? fighter.GroundHeight() : fighter.position.y) +
                          (alternate && !air ? 235 : 35),
                      fighter.direction, -1, parameters, 3);
    }
    if (air && fighter.sequence == 3 && EnteredFrame(fighter, 2)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void GuardAssist(Sanae& fighter, bool air, short recovery) {
    if (air) {
        if (LandSkill(fighter, 1)) {
            return;
        }
    } else {
        fighter.CheckLedge();
    }
    fighter.skill_index = 10;
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 1)) {
            BeginAssist(fighter, true);
            float parameters[] = {0, 0, 0};
            fighter.Spawn(822, fighter.position.x, fighter.position.y + 120,
                          fighter.direction, -1, parameters, 3);
        }
        if (air && EnteredFrame(fighter, recovery)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

template<bool air, bool distant>
__forceinline void Pillar(Sanae& fighter) {
    if (air) {
        if (LandSkill(fighter, 3)) {
            return;
        }
    } else {
        fighter.CheckLedge();
    }
    fighter.skill_index = 3;
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kFalling);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 4)) {
        BeginAssist(fighter, false);
        float parameters[] = {0, 0, 0};
        if (distant) {
            fighter.Spawn(825, fighter.position.x + fighter.direction * 350,
                          air ? fighter.position.y - 100 : fighter.position.y + 100,
                          fighter.direction, 1, parameters, 3);
        } else {
            fighter.Spawn(825, fighter.position.x + fighter.direction * 150,
                          fighter.position.y, fighter.direction, 1, parameters, 3);
        }
    }
    if (air && fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void SkipRecovery(CharacterEx& fighter, float speed) {
    fighter.CheckLedge();
    fighter.skill_index = 7;
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 4)) {
        BeginAssist(fighter, false);
        float parameters[] = {0, speed, 0};
        fighter.Spawn(826, fighter.position.x + fighter.direction * 100, fighter.position.y,
                      fighter.direction, 1, parameters, 3);
    }
    if (fighter.sequence == 2) {
        if (fighter.skill_levels[7] >= 4 && !fighter.sequence_time && EnteredFrame(fighter, 0)) {
            fighter.NextSequence();
            return;
        }
        if (fighter.skill_levels[7] >= 2 && EnteredFrame(fighter, 2)) {
            fighter.NextSequence();
            return;
        }
    }
}

__forceinline void TimedAssist(Sanae& fighter, bool fast) {
    fighter.CheckLedge();
    fighter.skill_index = 11;
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 4)) {
        BeginAssist(fighter, false);
        float parameters[] = {
            fighter.skill_levels[11] * (fast ? 30.0f : 60.0f) + (fast ? 120 : 240),
            fighter.skill_levels[11] * 2.5f + (fast ? 25 : 17.5f),
            0
        };
        fighter.Spawn(827, fighter.position.x + fighter.direction * 100, fighter.position.y,
                      fighter.direction, 1, parameters, 3);
    }
}

} // namespace sanae_update
