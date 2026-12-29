#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/yukari.h"
#include "fighters/yukari_shots.h"

#include <cmath>

// Air spin scales a fixed distance with the separate single-precision CRT call.
extern "C" __declspec(noinline) float __cdecl sqrtf(float);

namespace yukari_update {

using namespace action_update;

enum BarrierType { kNormalBarrier, kSparkBarrier };
enum SkillButton { kSkillB = 1, kSkillC = 2 };

__forceinline void AdvanceSkill(Yukari& fighter, int index, SkillButton button) {
    fighter.skill_index = static_cast<char>(index);
    if (!fighter.input.buttons[button]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
}

__forceinline void PayForSkill(Yukari& fighter) {
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
}

// The falling projectile snaps to the floor before stopping. The
// gate variant clears velocity before sampling the floor instead.
__forceinline bool StartGapSkill(Yukari& fighter, ShotStance stance, SkillButton button,
                                  int index) {
    if (stance == kGroundShot || fighter.sequence == 2) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            if (index == 8) {
                fighter.Stop();
            }
            fighter.position.y = fighter.GroundHeight();
            if (index == 0) {
                fighter.Stop();
            }
            fighter.SetSequence(2);
            return true;
        }
    }
    AdvanceSkill(fighter, index, button);
    if (EnteredSequence(fighter, 1) || (stance == kAirShot && EnteredSequence(fighter, 2))) {
        fighter.SetAction(stance == kAirShot ? Character::kFalling : Character::kIdle);
        return true;
    }
    return false;
}

__forceinline void FallingGap(Yukari& fighter, ShotStance stance, SkillButton button) {
    if (StartGapSkill(fighter, stance, button, 0)) {
        return;
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, stance == kGroundShot && button == kSkillB ? 3 : 4)) {
            fighter.collision = AttackObject::kHitContact;
            PayForSkill(fighter);
            float gap[3];
            gap[0] = 0;
            gap[1] = 0;
            gap[2] = 0;
            fighter.Spawn(810,
                          fighter.position.x + (button == kSkillB ? 300 : 600) * fighter.direction,
                          stance == kAirShot ? 640.0f : 0.0f, fighter.direction, 1, gap, 3);
            fighter.PlayCharacterSound(10);
        }
        if (stance == kAirShot && EnteredFrame(fighter, 7)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void ForwardGap(Yukari& fighter, SkillButton button) {
    fighter.CheckLedge();
    AdvanceSkill(fighter, 4, button);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 0) {
        if (fighter.frame == 2) {
            if (fighter.skill_levels[4] >= 2 &&
                fighter.frame_time >= (button == kSkillB ? 4 : 10)) {
                fighter.NextFrame();
                if (button == kSkillB) {
                    return;
                }
            }
            if (fighter.skill_levels[4] >= 4 && fighter.frame_time >= (button == kSkillB ? 2 : 8)) {
                fighter.NextFrame();
                if (button == kSkillB) {
                    return;
                }
            }
        }
        if (button == kSkillC && EnteredFrame(fighter, 3)) {
            fighter.speed.x = 20;
        }
        if (EnteredFrame(fighter, 5)) {
            if (button == kSkillC) {
                fighter.speed.x = 0;
            }
            PayForSkill(fighter);
            float gap[3];
            gap[0] = 0;
            gap[1] = 0;
            gap[2] = 0;
            fighter.Spawn(811, fighter.position.x + 100 * fighter.direction,
                          fighter.position.y + 145, fighter.direction, 1, gap, 3);
            fighter.PlayCharacterSound(17);
        }
    }
}

__forceinline void ReleaseGate(Yukari& fighter, SkillButton button, float type) {
    PayForSkill(fighter);
    float gate[3];
    gate[0] = 0;
    gate[1] = 0;
    gate[2] = type;
    fighter.Spawn(812, fighter.position.x + (button == kSkillB ? 200 : 400) * fighter.direction,
                  fighter.position.y + (button == kSkillB ? 120 : 360), fighter.direction, 1, gate,
                  3);
    fighter.PlayCharacterSound(21);
}

__forceinline void GateShot(Yukari& fighter, ShotStance stance, SkillButton button) {
    if (StartGapSkill(fighter, stance, button, 8)) {
        return;
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 4) && fighter.charging) {
            fighter.NextSequence();
            fighter.CreateEffect(62, fighter.position.x - 40 * fighter.direction,
                                 fighter.position.y + 158, fighter.direction, 1);
            return;
        }
        if (EnteredFrame(fighter, 5)) {
            ReleaseGate(fighter, button, 0);
        }
        if (stance == kAirShot && EnteredFrame(fighter, 8)) {
            fighter.gravity.y = 0.5f;
        }
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 2)) {
            ReleaseGate(fighter, button, 4);
        }
        if (stance == kAirShot && EnteredFrame(fighter, 5)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void SpinSound(Yukari& fighter) {
    if (fighter.sequence_time % 12 == 0) {
        fighter.PlayCommonSound(29);
    }
    fighter.rotation.z -= 40;
}

__forceinline void RisingSpin(Yukari& fighter) {
    if (fighter.sequence == 0 || fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 1;
    if (fighter.sequence >= 1 && fighter.sequence <= 3 && fighter.gravity.y != 0) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.sequence == 1) {
            SpinSound(fighter);
            if (fighter.speed.y < 10) {
                fighter.speed.y = 10;
            }
            if (fighter.collision != AttackObject::kNoContact) {
                ++fighter.action_data[0];
                if (fighter.action_data[0] >= 6 ||
                    (fighter.skill_levels[1] >= 3 && fighter.action_data[0] >= 5)) {
                    fighter.collision = AttackObject::kNoContact;
                    fighter.action_data[0] = 0;
                }
            }
        }
        if (fighter.IsLanding()) {
            fighter.Reset();
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(4);
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        PayForSkill(fighter);
        fighter.center.x = 0;
        fighter.center.y = 135;
        float spin[3];
        spin[0] = 0;
        spin[1] = 0;
        spin[2] = 1;
        if (fighter.skill_levels[1] >= 3) {
            spin[2] = 2;
        }
        fighter.Spawn(815, fighter.position.x, fighter.position.y + 135, fighter.direction, 1, spin,
                      3);
        fighter.speed.y = 20;
        fighter.gravity.y = 0.75f;
        fighter.PlayCharacterSound(12);
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.Reset();
    }
}

__forceinline void ForwardSpin(Yukari& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 1;
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        SpinSound(fighter);
        if (fighter.collision != AttackObject::kNoContact && fighter.sequence == 1 &&
            ++fighter.action_data[0] >= 6) {
            fighter.collision = AttackObject::kNoContact;
            fighter.action_data[0] = 0;
        }
    }
    BrakeForward(fighter, 0.75f);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        PayForSkill(fighter);
        float spin[3];
        spin[0] = 0;
        spin[1] = 0;
        spin[2] = 0;
        fighter.Spawn(815, fighter.position.x, fighter.position.y + 135, fighter.direction, 1, spin,
                      3);
        fighter.center.x = 0;
        fighter.center.y = 135;
        fighter.speed.x = 20;
        fighter.PlayCharacterSound(12);
    }
    if (fighter.sequence == 2 && fighter.skill_levels[1] >= 1 &&
        fighter.frame_time >= 20 - fighter.skill_levels[1]) {
        fighter.NextSequence();
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.Reset();
    }
}

__forceinline void SpinShot(Yukari& fighter, float* shot) {
    fighter.Spawn(802, fighter.position.x + 43 * fighter.direction, fighter.position.y + 107,
                  fighter.direction, 1, shot, 3);
}

// The two mirrored pairs have different speeds. The speed calculation
// uses a slightly wider spread than the one used for their headings.
__forceinline void AirSpin(Yukari& fighter, SkillButton button) {
    if (fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 1;
    if (fighter.sequence < 5) {
        if (fighter.sequence == 4) {
            fighter.gravity.y = 0.6f;
            fighter.speed.y -= fighter.gravity.y;
        }
        if (fighter.position.y + fighter.speed.y <= fighter.GroundHeight() && fighter.speed.y < 0) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(5);
            return;
        }
    }
    if (fighter.sequence == 3 && !fighter.sequence_time) {
        fighter.SpendSpirit(200, 120);
        fighter.collision = AttackObject::kHitContact;
        fighter.GainCardGauge(50);
        float shot[3];
        shot[0] = 0;
        shot[1] = button == kSkillB ? 12.0f : 25.0f;
        shot[2] = 0;
        SpinShot(fighter, shot);
        float near_x = button == kSkillB ? 135.0f : 330.0f;
        float far_x = button == kSkillB ? 225.0f : 420.0f;
        shot[0] = Atan2(135, near_x);
        shot[1] = sqrtf(near_x * near_x + 140 * 140) / 15;
        shot[2] = 2;
        SpinShot(fighter, shot);
        shot[0] = Atan2(-135, near_x);
        shot[1] = sqrtf(near_x * near_x + 140 * 140) / 15;
        SpinShot(fighter, shot);
        shot[0] = Atan2(-115, far_x);
        shot[1] = sqrtf(far_x * far_x + 120 * 120) / 15;
        SpinShot(fighter, shot);
        shot[0] = Atan2(115, far_x);
        shot[1] = sqrtf(far_x * far_x + 120 * 120) / 15;
        SpinShot(fighter, shot);
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 1 && fighter.sequence_time > 0) {
        fighter.NextSequence();
    }
}

__forceinline void HeldSpin(Yukari& fighter, ShotStance stance, SkillButton button, float angle) {
    if (stance == kGroundShot || fighter.sequence == 3) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(3);
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.rotation.z = 0;
            return;
        }
    }
    fighter.skill_index = 5;
    if (!fighter.input.buttons[button]) {
        fighter.charging = 0;
    }
    if (fighter.sequence == 1) {
        fighter.rotation.z -= 40;
        if ((fighter.action_data[0] >= 10 && !fighter.charging) || fighter.action_data[0] >= 120) {
            fighter.NextSequence();
            fighter.rotation.z = 0;
            return;
        }
        ++fighter.action_data[0];
    }
    AdvanceOrIdle(fighter);
    if (stance == kAirShot && EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (EnteredSequence(fighter, 1) && !fighter.action_data[0]) {
        PayForSkill(fighter);
        float spin[3];
        spin[0] = angle;
        spin[1] = 15;
        spin[2] = 0;
        if (fighter.skill_levels[5] >= 4) {
            spin[2] = 2;
        }
        fighter.Spawn(816, fighter.position.x, fighter.position.y + 135, fighter.direction, 1, spin,
                      3);
        fighter.center.x = 0;
        fighter.center.y = 135;
        fighter.PlayCharacterSound(12);
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, stance == kAirShot ? 7 : 8)) {
        fighter.PlayCharacterSound(18);
        fighter.collision = AttackObject::kHitContact;
        if (stance == kAirShot) {
            fighter.gravity.y = 0.5f;
            fighter.speed.y = 10;
            fighter.speed.x = -6;
        }
    }
}

__forceinline void StageEdge(Yukari& fighter, bool delayed) {
    fighter.CheckLedge();
    // Both variants check the B button.
    AdvanceSkill(fighter, 9, kSkillB);
    if (fighter.sequence != 0) {
        return;
    }
    if (delayed && EnteredFrame(fighter, 2)) {
        fighter.PlayCommonSound(72);
        fighter.CreateEffect(138,
            fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
            fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1);
    }
    if (fighter.frame == 2) {
        if (fighter.skill_levels[9] >= 4 && fighter.frame_time >= (delayed ? 30 : 10)) {
            fighter.NextFrame();
            return;
        }
        if (fighter.skill_levels[9] >= 3 && fighter.frame_time >= (delayed ? 40 : 13)) {
            fighter.NextFrame();
            return;
        }
        if (fighter.skill_levels[9] >= 2 && fighter.frame_time >= (delayed ? 50 : 15)) {
            fighter.NextFrame();
            return;
        }
    }
    if (EnteredFrame(fighter, 5)) {
        PayForSkill(fighter);
        float shot[3];
        shot[0] = 0;
        shot[1] = 0;
        shot[2] = delayed ? 0.0f : 1.0f;
        fighter.Spawn(817, (fighter.direction == -1) * 1280.0f, fighter.position.y + 100,
                      fighter.direction, 1, shot, 3);
        for (float i = 0; i < 10; ++i) {
            shot[0] = i * 36 - 20 + RandomRange(40);
            shot[1] = RandomRange(8) + 40.0f;
            shot[2] = 4;
            fighter.Spawn(810, fighter.position.x, fighter.position.y, fighter.direction,
                          1 - 2 * (Sin(-shot[0]) > 0), shot, 3);
        }
        if (!delayed) {
            fighter.action_data[0] = 1;
        }
        fighter.PlayCharacterSound(24);
    }
}

__forceinline void DeployBarrier(Yukari& fighter, ShotStance stance, SkillButton button,
                                 BarrierType barrier_type) {
    if (stance == kGroundShot || fighter.sequence == 1) {
        fighter.CheckLedge();
    }
    fighter.skill_index = barrier_type == kSparkBarrier ? 10 : 2;
    if (stance == kAirShot && fighter.sequence == 0) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.NextSequence();
            fighter.Stop();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (stance == kAirShot && EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (stance == kGroundShot || fighter.sequence == 0) {
        if (EnteredFrame(fighter, 7)) {
            fighter.collision = AttackObject::kHitContact;
            fighter.SpendSpirit(200, 120);
            fighter.GainCardGauge(25);
            if (barrier_type == kSparkBarrier) {
                float barrier[4];
                barrier[0] = 0;
                barrier[1] = 0;
                barrier[2] = 0;
                barrier[3] = button == kSkillC ? 1.0f : 0.0f;
                fighter.Spawn(822, fighter.position.x + 65 * fighter.direction,
                              fighter.position.y + 100, fighter.direction, 1, barrier, 4);
                fighter.PlayCharacterSound(13);
            } else {
                float barrier[3];
                barrier[0] = 0;
                barrier[1] = 0;
                barrier[2] = button == kSkillC ? 3.0f : 0.0f;
                if (button == kSkillB && fighter.skill_levels[2] >= 2) {
                    barrier[2] = 9;
                }
                fighter.Spawn(820, fighter.position.x + 65 * fighter.direction,
                              fighter.position.y + 100, fighter.direction, 1, barrier, 3);
                fighter.PlayCharacterSound(button == kSkillB ? 13 : 14);
            }
        }
        if (stance == kAirShot && EnteredFrame(fighter, 14)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void PlaceTrap(Yukari& fighter, int x) {
    fighter.collision = AttackObject::kHitContact;
    PayForSkill(fighter);
    ++fighter.skill_106_count;
    float trap[3];
    trap[0] = 0;
    trap[1] = static_cast<float>(fighter.skill_106_count);
    trap[2] = 0;
    fighter.Spawn(821, fighter.position.x + x * fighter.direction, fighter.position.y + 100,
                  fighter.direction, 1, trap, 3);
    fighter.PlayCharacterSound(19);
}

__forceinline void TrapSkill(Yukari& fighter, ShotStance stance, SkillButton button) {
    if (stance == kAirShot) {
        if (!fighter.input.buttons[button]) {
            fighter.charging = 0;
        }
        if (fighter.sequence == 2) {
            fighter.CheckLedge();
        }
        fighter.skill_index = 6;
        if (fighter.sequence < 2) {
            fighter.speed.y -= fighter.gravity.y;
            if (fighter.IsLanding()) {
                fighter.position.y = fighter.GroundHeight();
                fighter.SetSequence(2);
                fighter.Stop();
                return;
            }
        }
        AdvanceOrIdle(fighter);
        if (EnteredSequence(fighter, 1)) {
            fighter.SetAction(Character::kFalling);
        }
        if (EnteredSequence(fighter, 2)) {
            fighter.SetAction(Character::kFalling);
        }
    } else {
        fighter.CheckLedge();
        AdvanceSkill(fighter, 6, button);
        if (EnteredSequence(fighter, 1)) {
            fighter.SetAction(Character::kIdle);
        }
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 6) && fighter.charging) {
            fighter.NextSequence();
            fighter.CreateEffect(62,
                fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1);
        }
        if (EnteredFrame(fighter, 7)) {
            PlaceTrap(fighter, button == kSkillB ? 65 : 365);
        }
        if (stance == kAirShot && EnteredFrame(fighter, 14)) {
            fighter.gravity.y = 0.5f;
        }
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 2)) {
            PlaceTrap(fighter, button == kSkillB ? 215 : 515);
        }
        if (stance == kAirShot && EnteredFrame(fighter, 9)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

} // namespace yukari_update
