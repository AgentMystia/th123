#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/butterfly_skills.h"
#include "fighters/yuyuko.h"
#include "fighters/yuyuko_attacks.h"

namespace yuyuko_update {

using namespace action_update;
using namespace butterfly_update;

__forceinline void SpawnButterflies(Yuyuko& fighter, bool high, bool air) {
    int count = 4;
    if (fighter.skill_levels[0] >= 1) {
        count = 5;
    }
    if (fighter.skill_levels[0] >= 4) {
        count = 6;
    }
    float args[4];
    args[1] = 6;
    args[2] = 12;
    for (int i = 0; i < count; ++i) {
        if (air || high) {
            args[3] = static_cast<float>(i & 3);
            args[0] = (high ? -110.0f : -20.0f) - i * 10;
        } else {
            args[0] = -20.0f - i * 10;
            args[3] = static_cast<float>(i & 3);
        }
        fighter.Spawn(810, fighter.position.x + fighter.direction * 38,
                      fighter.position.y + 177, fighter.direction, 1, args, 4);
    }
    UseSkill(fighter, 10);
}

__forceinline void SpawnFan(Yuyuko& fighter, bool high) {
    float args[3];
    args[1] = 20;
    args[2] = 12;
    args[0] = high ? -45.0f : -60.0f;
    fighter.Spawn(811, fighter.position.x + fighter.direction * 38,
                  fighter.position.y + 177, fighter.direction, 1, args, 3);
    UseSkill(fighter, 6);
}

__forceinline void ButterflySkill(Yuyuko& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 0;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 4)) {
            SpawnButterflies(fighter, false, false);
        }
    }
}

__forceinline void TrailSpiral(Yuyuko& fighter, bool retreat, bool air) {
    if (fighter.action_values[1] < 30) {
        float args[4];
        if (!retreat) {
            args[0] = 80 - fighter.action_values[1] * 9;
            args[1] = Sin(fighter.action_values[1] * 10) * 20 + 2;
            args[2] = 0;
            args[3] = fighter.action_values[1];
            fighter.Spawn(812, fighter.position.x +
                          (Cos(-args[0]) * 100 + (fighter.action_values[1] * 5 - 85)) *
                          fighter.direction, fighter.position.y + 120 + Sin(-args[0]) * 40,
                          fighter.direction, 1, args, 4);
        } else {
            args[0] = air ? 20 - fighter.action_values[1] * 9 : -fighter.action_values[1] * 9 - 20;
            args[1] = Sin(fighter.action_values[1] * 10) * 10 + 3;
            args[2] = 6;
            args[3] = fighter.action_values[1];
            fighter.Spawn(812, fighter.position.x + Cos(-args[0]) * 50 * fighter.direction,
                          fighter.position.y + 135 + Sin(-args[0]) * 50,
                          fighter.direction, 1, args, 4);
        }
    }
    ++fighter.action_values[1];
}

__forceinline void ForwardSpiral(Yuyuko& fighter, bool air) {
    if (!air || fighter.sequence == 1) {
        fighter.CheckLedge();
    }
    if (air && !fighter.sequence && fighter.IsLanding()) {
        fighter.Stop();
        fighter.position.y = fighter.GroundHeight();
        fighter.NextSequence();
        fighter.action_data[0] = 0;
    }
    fighter.skill_index = 8;
    if (fighter.action_data[0] == 1) {
        TrailSpiral(fighter, false, air);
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

__forceinline void RetreatSpiral(Yuyuko& fighter) {
    if (!fighter.sequence) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        fighter.speed.x += 0.25f;
        if (fighter.speed.x > -2) {
            fighter.speed.x = -2;
        }
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetAction(Character::kLand);
            return;
        }
    }
    fighter.skill_index = 8;
    if (fighter.sequence == 1) {
        TrailSpiral(fighter, true, false);
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
    }
    if (EnteredSequence(fighter, 1)) {
        UseSkill(fighter, 10);
        fighter.action_data[0] = 1;
        fighter.speed.x = -15;
        fighter.speed.y = 10;
        fighter.gravity.y = 0.35f;
    }
}

__forceinline void SpiritWave(Yuyuko& fighter, int step) {
    fighter.CheckLedge();
    fighter.skill_index = 1;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 6)) {
            fighter.collision = AttackObject::kHitContact;
            float args[3] = { 0, 0, 0 };
            fighter.Spawn(815, fighter.position.x + fighter.direction * 95,
                          fighter.position.y + 150, fighter.direction, 1, args, 3);
            args[2] = 1;
            if (fighter.skill_levels[1] >= 1) {
                args[2] = 2;
            }
            if (fighter.skill_levels[1] >= 3) {
                args[2] = 3;
            }
            for (int i = 0; i < step * 5; i += step) {
                args[0] = static_cast<float>(i) - step * 2;
                fighter.Spawn(815, fighter.position.x + fighter.direction * 95,
                              fighter.position.y + 150, fighter.direction, 1, args, 3);
            }
            if (step == 8) {
                fighter.PlayCharacterSound(12);
                fighter.GainCardGauge(50);
            } else {
                fighter.GainCardGauge(50);
                fighter.PlayCharacterSound(12);
            }
            fighter.SpendSpirit(200, 120);
        }
    }
}

__forceinline void SpiritColumn(Yuyuko& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 5;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 6)) {
        fighter.collision = AttackObject::kHitContact;
        float args[3] = { 0, 20, 12 };
        fighter.Spawn(816, fighter.position.x + fighter.direction * 95,
                      fighter.position.y + 140, fighter.direction, 1, args, 3);
        args[2] = 1;
        fighter.PlayCharacterSound(16);
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 120);
    }
}

__forceinline void DelayedSpirits(Yuyuko& fighter, int count) {
    fighter.CheckLedge();
    fighter.skill_index = 9;
    HoldLight(fighter);
    if (fighter.action_data[0] == 1) {
        if (!(fighter.action_data[2] % 6) && fighter.action_data[1] > 0) {
            float args[4];
            args[0] = RandomRange(30) * 0.1f + 7;
            args[1] = RandomRange(30) * 0.1f + 10;
            args[2] = 1;
            args[3] = 2;
            if (fighter.skill_levels[9] >= 2) {
                args[3] = 3;
            }
            if (fighter.skill_levels[9] >= 4) {
                args[3] = 4;
            }
            fighter.Spawn(817, fighter.position.x + fighter.direction * 54,
                          fighter.position.y + 162, fighter.direction, 1, args, 4);
            --fighter.action_data[1];
            fighter.collision = AttackObject::kHitContact;
        }
        ++fighter.action_data[2];
    }
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 7)) {
        UseSkill(fighter, 19);
        fighter.action_data[0] = 1;
        fighter.action_data[1] = static_cast<short>(count);
        if (fighter.skill_levels[9] >= 3) {
            fighter.action_data[1] = static_cast<short>(count + 1);
        }
    }
}

__forceinline void AttachOpponent(Yuyuko& fighter) {
    fighter.opponent->position.x = fighter.position.x +
        fighter.direction * fighter.attack_frame->effect_x;
    fighter.opponent->position.y = fighter.position.y - fighter.attack_frame->effect_y;
}

// Fast capture plays its cue before the pose change. The slower version reverses those calls.
__forceinline void Capture(Yuyuko& fighter, bool fast) {
    if (fast) {
        fighter.PlayCharacterSound(21);
    }
    fighter.SetSequence(3);
    if (!fast) {
        fighter.PlayCharacterSound(21);
    }
    fighter.Stop();
    fighter.opponent->SetAction(101);
    AttachOpponent(fighter);
    fighter.OverrideCameraY(true, fighter.position.y);
    float args[3] = { 0, 0, 0 };
    fighter.Spawn(822, fighter.position.x + fighter.direction * 67,
                  fighter.position.y - 150, fighter.direction, 1, args, 3);
}

// Each retained spirit raises the timer for the group. Its fade later releases one slot.
__forceinline void ReleaseOpponent(Yuyuko& fighter, bool fast) {
    fighter.opponent->clamp_horizontal = true;
    fighter.opponent->knockback.x = 3;
    fighter.opponent->knockback.y = 7.5f;
    fighter.opponent->recovery_delay = 6000;
    fighter.opponent->limit = 100;
    fighter.opponent->SetAction(71);
    AttachOpponent(fighter);
    fighter.OverrideCameraY(false, 0);
    if (fast) {
        float base = 1000;
        if (fighter.weather == Character::kFastRecharge) {
            base = 1250;
        }
        float damage = base * (1 + fighter.skill_levels[10] * 0.1f);
        fighter.ApplyDamage(static_cast<int>(damage), 850, 1, true);
    } else {
        float damage = 1000 * (1 + fighter.skill_levels[10] * 0.1f) *
            (1 + (fighter.weather == Character::kFastRecharge) * 0.25f);
        fighter.ApplyDamage(static_cast<int>(damage), 850, 1, true);
    }
    fighter.speed.x = -3;
    fighter.speed.y = 2;
    fighter.gravity.y = 0.3f;
    if (fighter.state[Yuyuko::kCaptureCount] < 8) {
        float args[4] = { 0, 0, 3, fighter.state[Yuyuko::kCaptureCount] * 45.0f };
        fighter.Spawn(822, fighter.position.x + fighter.direction * 63,
                      fighter.position.y + 145, fighter.direction, 1, args, 4);
        ++fighter.state[Yuyuko::kCaptureCount];
    }
    fighter.PlayCharacterSound(11);
    fighter.state[Yuyuko::kCaptureTimer] =
        (fighter.state[Yuyuko::kCaptureCount] + 1) * 20 + fighter.skill_levels[10] * 30;
}

__forceinline void CaptureAttack(Yuyuko& fighter) {
    if (!fighter.sequence || fighter.sequence == 6) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 1 &&
        (fighter.collision == AttackObject::kHitContact ||
         fighter.collision == AttackObject::kArmoredHit)) {
        Capture(fighter, false);
        return;
    }
    if (fighter.sequence == 2 || fighter.sequence == 4 || fighter.sequence == 5) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(6);
            fighter.Stop();
            return;
        }
    }
    if (fighter.sequence == 3) {
        fighter.opponent->clamp_horizontal = false;
        fighter.action_values[0] -= 0.5f;
        if (fighter.action_values[0] < 0) {
            fighter.action_values[0] = 0;
        }
        fighter.SetVelocity(-45, fighter.action_values[0]);
        AttachOpponent(fighter);
        if (fighter.sequence_time >= 60) {
            fighter.NextSequence();
            fighter.opponent->SetAction(101);
            AttachOpponent(fighter);
            return;
        }
    }
    fighter.skill_index = 10;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 120);
        fighter.action_values[0] = 10.0f;
        fighter.SetVelocity(-45, fighter.action_values[0]);
        fighter.gravity.y = 0.4f;
        fighter.PlayCharacterSound(20);
        float args[3] = { 0, 0, 2 };
        fighter.Spawn(822, fighter.position.x + fighter.direction * 51,
                      fighter.position.y - 157, fighter.direction, -1, args, 3);
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time >= 30) {
            fighter.speed.x *= 0.75f;
            fighter.speed.y *= 0.8f;
            fighter.NextSequence();
            return;
        }
        if (fighter.opponent->position.y > fighter.opponent->GroundHeight()) {
            fighter.collision_limit = 1;
        } else {
            fighter.collision_limit = 0;
        }
    }
    if (fighter.sequence == 4) {
        if (!fighter.frame) {
            fighter.opponent->clamp_horizontal = false;
            AttachOpponent(fighter);
        }
        if (EnteredFrame(fighter, 1)) {
            ReleaseOpponent(fighter, false);
        }
    }
}

__forceinline void Scatter(Yuyuko& fighter) {
    float args[3];
    args[2] = 2;
    for (int i = 0; i < 12; ++i) {
        args[0] = -static_cast<float>(RandomRange(360));
        args[1] = RandomRange(15) + 10.0f;
        fighter.Spawn(825, fighter.position.x + Cos(-args[0]) * 100 * fighter.direction,
                      fighter.position.y + Sin(-args[0]) * 20,
                      fighter.direction, 1 - 2 * (Sin(-args[0]) > 0), args, 3);
    }
}

__forceinline void ButterflyDash(Yuyuko& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 3;
    HoldLight(fighter);
    if (fighter.sequence == 1) {
        int minimum;
        minimum = 4;
        if (fighter.skill_levels[3] >= 1) {
            minimum = 0;
        }
        fighter.speed.x -= 0.5f;
        if (fighter.speed.x < 9) {
            fighter.speed.x = 9.0f;
        }
        if (fighter.sequence_time >= 25 ||
            ((fighter.opponent->position.x - fighter.position.x) * fighter.direction <= 120 &&
             fighter.sequence_time >= minimum)) {
            fighter.NextSequence();
            if (fighter.skill_levels[3] >= 3) {
                fighter.SetSequence(3);
            }
            return;
        }
        if (!(fighter.sequence_time % 2)) {
            DashButterfly(fighter);
        }
    }
    if (fighter.sequence == 2) {
        StopDash(fighter, 4);
    }
    if (fighter.sequence == 3) {
        StopDash(fighter, 2);
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kIdle);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = 15;
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.PlayCharacterSound(14);
        SkillFlash(fighter, -1);
    }
    if ((fighter.sequence == 2 || fighter.sequence == 3) && EnteredFrame(fighter, 2)) {
        fighter.PlayCharacterSound(11);
    }
    if (fighter.sequence == 3 && EnteredFrame(fighter, 2)) {
        Scatter(fighter);
    }
}

__forceinline void SpawnPetal(Yuyuko& fighter, int x, int y, bool air) {
    float args[3];
    args[0] = static_cast<float>(RandomRange(360));
    args[1] = 0;
    args[2] = 0;
    if (!air && fighter.sequence == 1) {
        args[2] = 5;
    }
    if (x >= 0) {
        fighter.Spawn(826, fighter.position.x + fighter.direction * x,
                      fighter.position.y + y, fighter.direction, 1, args, 3);
    } else {
        fighter.Spawn(826, fighter.position.x - fighter.direction * -x,
                      fighter.position.y + y, fighter.direction, 1, args, 3);
    }
}

__forceinline void PetalWheel(Yuyuko& fighter) {
    if (fighter.frame >= 7) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 7;
    fighter.speed.x += 0.5f;
    if (fighter.speed.x > 0) {
        fighter.speed.x = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
    if (EnteredFrame(fighter, 1)) {
        fighter.speed.x = -20;
    }
    if (EnteredFrame(fighter, 2)) {
        fighter.PlayCharacterSound(17);
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        SpawnPetal(fighter, 45, 26, false);
    }
    if (EnteredFrame(fighter, 3)) {
        SpawnPetal(fighter, 58, 217, false);
    }
    if (EnteredFrame(fighter, 4)) {
        SpawnPetal(fighter, 5, 266, false);
    }
    if (EnteredFrame(fighter, 5)) {
        SpawnPetal(fighter, -64, 234, false);
    }
    if (EnteredFrame(fighter, 6)) {
        SpawnPetal(fighter, -90, 132, false);
    }
}

__forceinline void StartVeil(Yuyuko& fighter, bool fast) {
    float args[3] = { 0, 0, 2 };
    if (fighter.sequence == (fast ? 3 : 1)) {
        args[2] = 0;
    }
    if (fighter.sequence == (fast ? 4 : 2)) {
        args[2] = 3;
    }
    fighter.Spawn(827, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
    fighter.speed.x = fast ? 12.5f : 8;
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
    fighter.PlayCharacterSound(22);
    SkillFlash(fighter, -1);
}

__forceinline void Veil(Yuyuko& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 11;
    HoldLight(fighter);
    if (fighter.speed.x > 0) {
        BrakeForward(fighter, 0.5f);
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.SetAction(Character::kIdle);
    }
    if (EnteredFrame(fighter, 8)) {
        StartVeil(fighter, false);
    }
}

} // namespace yuyuko_update
