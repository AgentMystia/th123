#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/meirin.h"
#include "fighters/meirin_update.h"

namespace meirin_update {

using namespace action_update;

__forceinline void SpendSkill(Meirin& fighter) {
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
}

// Frames 2 and 3 move in one-frame bursts. Remove the previous burst before
// advancing, then launch the next one only on the frame boundary.
__forceinline void StepRush(Meirin& fighter, float speed) {
    if (fighter.sequence == 0 || fighter.sequence == 3) {
        if (EnteredFrame(fighter, 2)) {
            fighter.speed.x = 0;
        }
        if (EnteredFrame(fighter, 3)) {
            fighter.speed.x = 0;
        }
    }
    if (fighter.Advance()) {
        fighter.SetSequence(1);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kIdle);
    }
    if (fighter.sequence == 0 || fighter.sequence == 3) {
        if (EnteredFrame(fighter, 2)) {
            fighter.speed.x = 48;
        }
        if (EnteredFrame(fighter, 3)) {
            fighter.speed.x = 48;
        }
        if (EnteredFrame(fighter, 6)) {
            SpawnAtEffectPoint(fighter, 810, 0);
        }
        if (EnteredFrame(fighter, 7)) {
            float parameters[] = {0, 0, 9};
            fighter.Spawn(810, fighter.position.x, fighter.position.y,
                          fighter.direction, 1, parameters, 3);
            fighter.speed.x = speed;
            fighter.speed.y = 4;
            fighter.gravity.y = 0.4f;
            SpendSkill(fighter);
            fighter.PlayCharacterSound(6);
        }
    }
    if (fighter.sequence == 3 && EnteredFrame(fighter, 6)) {
        ResetContact(fighter);
    }
}

__forceinline void EmitWave(Meirin& fighter, float (&parameters)[3]) {
    fighter.Spawn(811, fighter.position.x + fighter.direction * (40 + Cos(-parameters[0]) * 60),
                  fighter.position.y + 115 + Sin(-parameters[0]) * 60,
                  fighter.direction, 1, parameters, 3);
}

__forceinline void WaveBarrage(Meirin& fighter, float speed) {
    fighter.CheckLedge();
    fighter.skill_index = 4;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.GainCardGauge(50);
        fighter.CreateEffect(127, fighter.position.x + 0, fighter.position.y,
                             fighter.direction, -1);
        fighter.SpendSpirit(200, 120);
        fighter.action_data[0] = 4;
        if (fighter.skill_levels[4] >= 3) {
            fighter.action_data[0] = 3;
        }
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % fighter.action_data[0] == 0) {
            fighter.PlayCharacterSound(7);
            float parameters[] = {
                Sin(fighter.action_values[0] * 25) * 45,
                speed,
                static_cast<float>(static_cast<int>(fighter.action_values[0]) % 7),
            };
            EmitWave(fighter, parameters);
            parameters[0] = Sin(fighter.action_values[0] * 25) * -45;
            EmitWave(fighter, parameters);
            ++fighter.action_values[0];
        }
        if (fighter.sequence_time >= 21) {
            fighter.NextSequence();
            ResetContact(fighter);
        }
    }
}

__forceinline void EndBarrage(Meirin& fighter) {
    float parameters[] = {0, 0, 14};
    fighter.Spawn(811, fighter.position.x + fighter.direction * 192,
                  fighter.position.y + 115, fighter.direction, 1, parameters, 3);
}

__forceinline void SetKickSpeed(Meirin& fighter, float x, float y, float gravity) {
    fighter.PlayCharacterSound(9);
    SpendSkill(fighter);
    fighter.speed.x = x;
    fighter.speed.y = y;
    fighter.gravity.y = gravity;
}

__forceinline void LaunchKick(Meirin& fighter, bool air, float x, float y,
                              float gravity, float drag) {
    fighter.skill_index = 8;
    if (fighter.sequence == 2) {
        fighter.CheckLedge();
    } else if (air || fighter.sequence == 1 || (fighter.sequence == 0 && fighter.frame >= 6)) {
        fighter.speed.x -= drag;
        if (fighter.speed.x < 1) {
            fighter.speed.x = 1;
        }
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(2);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 2)) {
        fighter.SetAction(Character::kFalling);
    }
    if (fighter.sequence == 0) {
        if (air) {
            if (EnteredFrame(fighter, 1)) {
                SetKickSpeed(fighter, x, y, gravity);
                SpawnAtEffectPoint(fighter, 812, 1);
            }
        } else {
            if (EnteredFrame(fighter, 5)) {
                SpawnAtEffectPoint(fighter, 812, 1);
            }
            if (EnteredFrame(fighter, 6)) {
                SetKickSpeed(fighter, x, y, gravity);
            }
        }
        if (EnteredFrame(fighter, air ? 5 : 10)) {
            fighter.PlayCharacterSound(10);
            float parameters[] = {0, 0, 0};
            fighter.Spawn(812, fighter.position.x, fighter.position.y,
                          fighter.direction, 1, parameters, 3);
            if (fighter.skill_levels[8] >= 3) {
                fighter.collision_limit = 1;
            }
        }
        if (EnteredFrame(fighter, air ? 6 : 11)) {
            fighter.collision_limit = 1;
        }
    }
}

// The upper half of the ring is drawn behind the fighter.
__forceinline void ScatterRays(Meirin& fighter, float (&parameters)[3],
                               float count, float step, float base_speed) {
    for (float i = 0; i < count; ++i) {
        parameters[0] = i * step + RandomRange(25);
        parameters[1] = RandomRange(40) * 0.1f + base_speed;
        parameters[2] = 2;
        fighter.Spawn(848, fighter.position.x, fighter.position.y, fighter.direction,
                      1 - 2 * (Sin(-parameters[0]) >= 0), parameters, 3);
    }
}

__forceinline void RisingWave(Meirin& fighter, bool rush) {
    fighter.CheckLedge();
    fighter.skill_index = 1;
    AdvanceOrIdle(fighter);
    if (rush && EnteredFrame(fighter, 4)) {
        fighter.speed.x = 30;
    }
    if (EnteredFrame(fighter, 5)) {
        if (rush) {
            fighter.speed.x = 0;
        }
        float parameters[3];
        parameters[0] = -85;
        parameters[1] = 0;
        if (fighter.skill_levels[1] >= 1) {
            parameters[2] = 0;
            if (fighter.skill_levels[1] >= 3) {
                parameters[2] = 5;
            }
            EmitAtFrame(fighter, 815, parameters);
        }
        parameters[2] = 1;
        EmitAtFrame(fighter, 815, parameters);
        parameters[2] = 2;
        EmitAtFrame(fighter, 815, parameters);
        parameters[2] = 3;
        EmitAtFrame(fighter, 815, parameters);
        SkillFlash(fighter, -1);
        ScatterRays(fighter, parameters, 8, 45, 11);
        fighter.PlayCharacterSound(11);
        SpendSkill(fighter);
    }
}

__forceinline void DelayedWave(Meirin& fighter, bool slow) {
    fighter.CheckLedge();
    fighter.skill_index = 5;
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 1)) {
        fighter.PlayCharacterSound(12);
    }
    if (fighter.frame == 2) {
        int delay = slow ? 50 : 20;
        if (fighter.skill_levels[5] >= 2) {
            delay = slow ? 45 : 17;
        }
        if (fighter.skill_levels[5] >= 3) {
            delay = slow ? 40 : 15;
        }
        if (fighter.skill_levels[5] >= 4) {
            delay = slow ? 30 : 10;
        }
        if (fighter.frame_time >= delay) {
            fighter.NextFrame();
        }
    }
    if (EnteredFrame(fighter, 3)) {
        float parameters[] = {0, 0, 0};
        EmitAtFrame(fighter, 816, parameters);
        parameters[2] = 1;
        EmitAtFrame(fighter, 816, parameters);
        parameters[2] = 2;
        EmitAtFrame(fighter, 816, parameters);
        parameters[2] = 3;
        for (int i = 0; i < 10; ++i) {
            parameters[0] = static_cast<float>(RandomRange(360));
            parameters[1] = static_cast<float>(RandomRange(20)) + 10;
            EmitAtFrame(fighter, 816, parameters);
        }
        ScatterRays(fighter, parameters, 10, 36, 16);
        SkillFlash(fighter, -1);
        fighter.PlayCharacterSound(13);
        SpendSkill(fighter);
        fighter.ShakeCamera(8);
    }
}

__forceinline void CounterStance(Meirin& fighter, int duration) {
    fighter.CheckLedge();
    fighter.skill_index = 9;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(14);
        SkillFlash(fighter, -1);
        SpendSkill(fighter);
        fighter.collision = AttackObject::kHitContact;
        float parameters[] = {0, 0, 0};
        fighter.Spawn(817, fighter.position.x, fighter.position.y,
                      fighter.direction, -1, parameters, 3);
        parameters[2] = 2;
        fighter.Spawn(817, fighter.position.x, fighter.position.y,
                      fighter.direction, 1, parameters, 3);
        // This skill cannot replace the stronger counter granted by a spell.
        if (fighter.forced_counters <= 1) {
            fighter.forced_counters = 1;
            fighter.counter_time = (fighter.skill_levels[9] + 4) * duration;
            fighter.counter_tint_angle = 0;
        }
    }
    if (fighter.sequence == 1 && fighter.sequence_time % 10 == 0) {
        float parameters[] = {0, 0, 1};
        fighter.Spawn(817, fighter.position.x, fighter.position.y,
                      fighter.direction, 1, parameters, 3);
    }
}

__forceinline void StrikeGround(Meirin& fighter, bool charged, bool rolling, float speed) {
    fighter.PlayCharacterSound(rolling ? 16 : 15);
    fighter.ShakeCamera(charged ? 7.0f : 5.0f);
    fighter.CreateEffect(58, fighter.position.x + fighter.direction * 72,
                         fighter.position.y, fighter.direction, -1);
    fighter.GainCardGauge(50);
    fighter.SpendSpirit(200, 120);
    fighter.collision = AttackObject::kHitContact;
    if (rolling) {
        float parameters[] = {0, speed, 0};
        if (fighter.skill_levels[6] >= 3) {
            parameters[2] = 2;
        }
        if (fighter.skill_levels[6] >= 4) {
            parameters[2] = 3;
        }
        fighter.Spawn(821, fighter.position.x + fighter.direction * 72,
                      fighter.position.y, fighter.direction, 1, parameters, 3);
        if (charged) {
            fighter.Spawn(821, fighter.position.x + fighter.direction * 72,
                          fighter.position.y, -fighter.direction, 1, parameters, 3);
        }
    } else {
        float parameters[] = {0, 0, charged ? 1.0f : 0.0f};
        if (fighter.skill_levels[2] >= 1) {
            parameters[2] = charged ? 3.0f : 2.0f;
        }
        if (fighter.skill_levels[2] >= 4) {
            parameters[2] = charged ? 5.0f : 4.0f;
        }
        fighter.Spawn(820, fighter.position.x + fighter.direction * 72,
                      fighter.position.y, fighter.direction, -1, parameters, 3);
    }
}

__forceinline void GroundWave(Meirin& fighter, int button, bool rolling, float speed) {
    fighter.CheckLedge();
    fighter.skill_index = rolling ? 6 : 2;
    CheckCharge(fighter, button);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 3) && fighter.charging) {
            fighter.CreateEffect(62, fighter.position.x - fighter.direction * 9,
                                 fighter.position.y + 73, fighter.direction, 1);
            fighter.NextSequence();
            return;
        }
        if (EnteredFrame(fighter, 4)) {
            StrikeGround(fighter, false, rolling, speed);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 2)) {
        StrikeGround(fighter, true, rolling, speed);
    }
}

__forceinline void DiveKick(Meirin& fighter, float drag) {
    if (fighter.sequence == 0 || fighter.sequence == 6) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(6);
            return;
        }
    }
    if (fighter.sequence == 2) {
        fighter.action_values[0] -= drag;
        if (fighter.action_values[0] <= 3) {
            fighter.action_values[0] = 3;
        }
        fighter.SetVelocity(-25, fighter.action_values[0]);
        if (fighter.sequence_time >= 20) {
            fighter.gravity.y = 0.5f;
            fighter.NextSequence();
            return;
        }
    }
    fighter.skill_index = 10;
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 4) {
        if (!fighter.sequence_time && !fighter.frame_time && !fighter.frame &&
            fighter.skill_levels[10] >= 4) {
            fighter.NextSequence();
            return;
        }
        if (EnteredFrame(fighter, 2) && fighter.skill_levels[10] >= 3) {
            fighter.NextSequence();
            return;
        }
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(20);
        fighter.SetVelocity(-25, fighter.action_values[0]);
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 120);
        SkillFlash(fighter, -1);
    }
    if (EnteredSequence(fighter, 2)) {
        float parameters[] = {0, 0, 0};
        fighter.Spawn(822, fighter.position.x, fighter.position.y,
                      fighter.direction, 1, parameters, 3);
        parameters[2] = 1;
        fighter.Spawn(822, fighter.position.x, fighter.position.y,
                      fighter.direction, 1, parameters, 3);
    }
}

__forceinline void RepeatShot(Meirin& fighter, bool heavy) {
    fighter.CheckLedge();
    fighter.skill_index = 3;
    if (fighter.action_data[0]) {
        if (fighter.action_data[0] % 7 == 1 &&
            (heavy ? fighter.action_data[0] <= 29 : fighter.action_data[0] <= 15)) {
            fighter.PlayCharacterSound(17);
            float parameters[] = {0, 0, heavy ? 1.0f : 0.0f};
            if (fighter.skill_levels[3] >= 2) {
                parameters[2] = heavy ? 2.0f : 1.0f;
            }
            if (!heavy && fighter.skill_levels[3] >= 4) {
                parameters[2] = 2;
            }
            EmitAtFrame(fighter, 825, parameters);
        }
        ++fighter.action_data[0];
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0) {
        if (fighter.frame == 0 && fighter.skill_levels[3] >= 1 && fighter.frame_time >= 2) {
            fighter.NextFrame();
            return;
        }
        if (EnteredFrame(fighter, heavy ? 15 : 8)) {
            SpendSkill(fighter);
            fighter.action_data[0] = 1;
            fighter.collision = AttackObject::kHitContact;
        }
        if (!heavy && fighter.frame == 15) {
            // 724316 reads a stack slot at level zero. Use the level-one
            // duration outside the isolated byte-comparison build.
            int delay;
#ifndef TH123_MATCH_RETAIL_LAYOUT
            delay = 10;
#endif
            if (fighter.skill_levels[3] >= 1) {
                delay = 10;
            }
            if (fighter.skill_levels[3] >= 3) {
                delay = 5;
            }
            if (fighter.frame_time >= delay) {
                fighter.NextFrame();
            }
        }
    }
}

__forceinline void ChargeOrb(Meirin& fighter, int button, int minimum, int maximum) {
    fighter.CheckLedge();
    fighter.skill_index = 7;
    CheckCharge(fighter, button);
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 40 == 0) {
            fighter.PlayCharacterSound(18);
        }
        if (fighter.sequence_time >= minimum &&
            (!fighter.charging || fighter.sequence_time >= maximum)) {
            fighter.NextSequence();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        float parameters[] = {0, 0, 0};
        EmitAtFrame(fighter, 826, parameters);
        parameters[2] = 1;
        fighter.Spawn(
            826, fighter.position.x + fighter.direction * fighter.attack_frame->secondary_effect_x,
            fighter.position.y - fighter.attack_frame->secondary_effect_y,
            fighter.direction, 1, parameters, 3);
        parameters[2] = 6;
        fighter.Spawn(826, fighter.position.x + fighter.direction * 110,
                      fighter.position.y + 100, fighter.direction, 1, parameters, 3);
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        fighter.GainCardGauge(50);
        fighter.collision = AttackObject::kHitContact;
        fighter.PlayCharacterSound(19);
        fighter.TrackOpponent(20, -20);
        fighter.SpendSpirit(200, 120);

        // The charging object increments action_data[0] on contact.
        float parameters[4];
        parameters[0] = fighter.aim_angle;
        parameters[1] = 17.5f;
        if (fighter.skill_levels[7] >= 3) {
            parameters[1] = 25;
        }
        parameters[2] = 3;
        parameters[3] = static_cast<float>(fighter.action_data[0]);
        fighter.Spawn(826, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1, parameters, 4);
    }
}

__forceinline void ScatterShot(Meirin& fighter, bool heavy, bool air) {
    fighter.skill_index = 11;
    if (fighter.sequence == 1) {
        int limit = heavy ? 18 : 12;
        if (fighter.skill_levels[11] >= 2) {
            limit = heavy ? 20 : 14;
        }
        if (fighter.skill_levels[11] >= 3) {
            limit = heavy ? 22 : 16;
        }
        if (fighter.skill_levels[11] >= 4) {
            limit = heavy ? 24 : 18;
        }
        if (fighter.action_data[1] <= limit) {
            float parameters[3];
            if (air) {
                parameters[0] = static_cast<float>(RandomRange(100)) + 40;
            } else {
                parameters[0] = -static_cast<float>(RandomRange(60)) - 60;
            }
            parameters[1] = RandomRange(50) * 0.1f + 10;
            parameters[2] = fighter.action_values[0];
            fighter.Spawn(827,
                          fighter.position.x + fighter.direction *
                              (fighter.attack_frame->effect_x +
                               Cos(-parameters[0]) * (parameters[1] * 8)),
                          fighter.position.y - fighter.attack_frame->effect_y +
                              Sin(-parameters[0]) * (parameters[1] * 4),
                          fighter.direction, 1, parameters, 3);
            ++fighter.action_data[1];
        }
        ++fighter.action_values[0];
        if (fighter.action_values[0] >= 7) {
            fighter.action_values[0] -= 7;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.GainCardGauge(50);
        fighter.collision = AttackObject::kHitContact;
        fighter.SpendSpirit(200, 120);
        fighter.PlayCharacterSound(2);
        float parameters[] = {0, 0, 14};
        fighter.Spawn(827, fighter.position.x, fighter.position.y,
                      fighter.direction, 1, parameters, 3);
    }
    if (air) {
        if (fighter.sequence == 2 && EnteredFrame(fighter, 5)) {
            fighter.gravity.y = 0.5f;
        }
        if (EnteredSequence(fighter, 3)) {
            fighter.SetAction(Character::kFalling);
            return;
        }
    }
}

__forceinline void Sweep(Meirin& fighter) {
    if (fighter.action_data[0] > 0 && fighter.frame < 7 && fighter.action_data[0] < 12) {
        fighter.action_data[2] = static_cast<short>(RandomU32() % 35);
        float parameters[3];
        parameters[0] = static_cast<float>(-20 - fighter.action_data[2]);
        parameters[1] = static_cast<float>(static_cast<short>(RandomU32() % 5 + 10));
        parameters[2] = 0;
        fighter.Spawn(
            807, fighter.position.x + (fighter.action_data[0] + 1) * fighter.direction * 20,
            fighter.position.y, fighter.direction, 1, parameters, 3);
        parameters[0] = static_cast<float>(RandomU32() % 360);
        parameters[1] = 0;
        parameters[2] = 1;
        fighter.Spawn(
            801, fighter.position.x + (fighter.action_data[0] + 1) * fighter.direction * 20,
            fighter.position.y, fighter.direction, 1, parameters, 3);
        if (fighter.action_data[0] == 1) {
            fighter.PlayCharacterSound(0);
            fighter.SpendSpirit(200, 120);
        }
        ++fighter.action_data[0];
    }
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 5)) {
        fighter.action_data[0] = 1;
    }
}

} // namespace meirin_update
