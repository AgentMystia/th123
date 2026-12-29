#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/sakuya.h"
#include "fighters/sakuya_shots.h"

namespace sakuya_update {

using namespace action_update;

enum SkillButton { kSkillB = 1, kSkillC = 2 };

__forceinline void PayForSkill(Sakuya& fighter) {
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
}

__forceinline void SkillFlash(Sakuya& fighter) {
    fighter.CreateEffect(128, fighter.position.x + 200 * fighter.direction, fighter.position.y,
                         fighter.direction, -1);
}

__forceinline void RingBurst(Sakuya& fighter, float radius) {
    for (float i = 0; i < 6; ++i) {
        float shot[3];
        shot[0] = i * 60;
        shot[1] = radius;
        shot[2] = 2;
        fighter.Spawn(810, fighter.position.x, fighter.position.y + 118, fighter.direction, 1, shot,
                      3);
        shot[2] = 3;
        fighter.Spawn(810, fighter.position.x, fighter.position.y + 118, fighter.direction, 1, shot,
                      3);
    }
}

__forceinline void LaunchAirRing(Sakuya& fighter) {
    RingBurst(fighter, 150);
    if (fighter.IsLanding()) {
        SkillFlash(fighter);
    }
    PayForSkill(fighter);
    fighter.PlayCharacterSound(10);
    fighter.gravity.y = 0.6f;
}

__forceinline void SustainRing(Sakuya& fighter, ShotStance stance, int duration) {
    // The grounded version decelerates in both phases. Contact refresh
    // starts only when the knives are active.
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        if (stance == kGroundShot) {
            fighter.action_values[0] -= 1.5f;
            if (fighter.action_values[0] < 2) {
                fighter.action_values[0] = 2;
            }
            fighter.SetVelocity(-50, fighter.action_values[0]);
        }
        if (fighter.sequence == 2) {
            if (fighter.collision != AttackObject::kNoContact && fighter.collision_limit > 0 &&
                ++fighter.action_data[0] >= 8) {
                fighter.action_data[0] = 0;
                fighter.collision = AttackObject::kNoContact;
            }
            if (fighter.sequence_time >= duration) {
                fighter.NextSequence();
            }
        }
    }
}

__forceinline void LandRing(Sakuya& fighter) {
    fighter.position.y = fighter.GroundHeight();
    fighter.Stop();
    fighter.SetSequence(5);
}

__forceinline void GroundRing(Sakuya& fighter, SkillButton button) {
    if (!fighter.sequence || fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 0;
    SustainRing(fighter, kGroundShot, button == kSkillB ? 25 : 35);
    if (fighter.sequence == 3 || fighter.sequence == 4) {
        fighter.collision = AttackObject::kHitContact;
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            LandRing(fighter);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        RingBurst(fighter, button == kSkillC ? 200 : 150);
        SkillFlash(fighter);
        if (button == kSkillB) {
            fighter.SpendSpirit(200, 120);
            fighter.PlayCharacterSound(10);
            fighter.GainCardGauge(50);
        } else {
            PayForSkill(fighter);
            fighter.PlayCharacterSound(10);
        }
        fighter.action_values[0] = button == kSkillB ? 22.0f : 30.0f;
        fighter.gravity.y = 0.6f;
        if (fighter.skill_levels[0] >= 1) {
            fighter.gravity.y = 0.75f;
        }
        if (fighter.skill_levels[0] >= 3) {
            fighter.gravity.y = 0.9f;
        }
        fighter.SetVelocity(-50, fighter.action_values[0]);
    }
    if (fighter.sequence == 5) {
        if (fighter.frame == 0) {
            if (fighter.frame_time == 6 && fighter.skill_levels[0] >= 1) {
                fighter.NextFrame();
                return;
            }
            if (fighter.frame_time == 4 && fighter.skill_levels[0] >= 3) {
                fighter.NextFrame();
                return;
            }
        }
        if (fighter.frame == 1) {
            if (fighter.frame_time == 7 && fighter.skill_levels[0] >= 1) {
                fighter.SetAction(Character::kIdle);
                return;
            }
            if (fighter.frame_time == 5 && fighter.skill_levels[0] >= 3) {
                fighter.SetAction(Character::kIdle);
            }
        }
    }
}

__forceinline void ClockFace(Sakuya& fighter, SkillButton button) {
    fighter.CheckLedge();
    fighter.skill_index = 4;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        float hand[4];
        hand[0] = 0;
        hand[1] = button == kSkillB ? 14.0f : 20.0f;
        hand[2] = 0;
        hand[3] = button == kSkillB ? 120.0f : 60.0f;
        fighter.Spawn(815, fighter.position.x, fighter.position.y + 118, 1, 1, hand, 4);
        hand[0] = static_cast<float>(RandomRange(360));
        hand[1] = button == kSkillB ? 15.0f : 20.0f;
        hand[2] = 2;
        fighter.Spawn(815, fighter.position.x, fighter.position.y + 118, fighter.direction, 1, hand,
                      4);
        hand[1] = button == kSkillB ? 15.0f : 20.0f;
        hand[2] = 3;
        fighter.Spawn(815, fighter.position.x, fighter.position.y + 118, fighter.direction, 1, hand,
                      button == kSkillB ? 3 : 4);
        hand[1] = button == kSkillB ? -15.0f : -20.0f;
        hand[2] = 4;
        fighter.Spawn(815, fighter.position.x, fighter.position.y + 118, fighter.direction, 1, hand,
                      4);
        SkillFlash(fighter);
        PayForSkill(fighter);
        fighter.PlayCharacterSound(14);
    }
}

__forceinline void Orbit(Sakuya& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 8;
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        float count = 4;
        if (fighter.skill_levels[8] >= 2) {
            count = 5;
        }
        if (fighter.skill_levels[8] >= 3) {
            count = 6;
        }
        if (fighter.skill_levels[8] >= 4) {
            count = 8;
        }
        float i = 0;
        const double limit = count;
        for (; i < limit; ++i) {
            float shot[4];
            shot[0] = 360 / count * i;
            shot[1] = 50;
            shot[2] = 0;
            shot[3] = i + 1;
            fighter.Spawn(820, fighter.position.x, fighter.position.y + 100, fighter.direction, 1,
                          shot, 4);
        }
        fighter.orbit_count = static_cast<short>(count);
        fighter.collision = AttackObject::kHitContact;
        SkillFlash(fighter);
        PayForSkill(fighter);
        fighter.PlayCharacterSound(14);
    }
}

enum KnifePattern { kSpread, kReturn, kUpward };

__forceinline void SpreadWave(Sakuya& fighter, SkillButton button, bool charged) {
    // The action can normally be selected only with a learned skill.
    float waves;
#ifndef TH123_MATCH_RETAIL_LAYOUT
    if (fighter.skill_levels[1] < 0) {
        return;
    }
#endif
    if (fighter.skill_levels[1] == 0) {
        waves = 3;
    }
    if (fighter.skill_levels[1] >= 1) {
        waves = 4;
    }
    if (fighter.skill_levels[1] >= 4) {
        waves = 5;
    }
    if (fighter.action_data[1] % 2 == 0 && fighter.action_values[0] < waves) {
        float shot[3];
        if (button == kSkillC || !charged) {
            shot[1] = 14 - fighter.action_values[0];
            shot[2] = 0;
        }
        for (float i = 0; i < (charged ? 4 : 3); ++i) {
            if (button == kSkillC) {
                shot[0] = i * 5 - 5 - 135 - fighter.action_values[0] * 3;
            } else if (charged) {
                shot[0] = -45 - fighter.action_values[0] * 3 - i * 5;
                shot[1] = 14 - fighter.action_values[0];
                shot[2] = 0;
            } else {
                shot[0] = i * 5 - 5 - 45 - fighter.action_values[0] * 3;
            }
            int offset = button == kSkillB ? 15 : -20;
            fighter.Spawn(811,
                          fighter.position.x + (Cos(-shot[0]) * 70 + offset) * fighter.direction,
                          fighter.position.y + Sin(-shot[0]) * 70 + 100, fighter.direction, 1, shot,
                          3);
        }
        ++fighter.action_values[0];
    }
    ++fighter.action_data[1];
}

__forceinline void ThrowKnife(Sakuya& fighter, SkillButton button,
                              KnifePattern pattern, bool charged) {
    if (pattern == kSpread) {
        fighter.action_data[0] = charged ? 2 : 1;
    }
    if (pattern == kReturn) {
        float shot[4];
        shot[0] = button == kSkillB ? -45.0f : -135.0f;
        shot[1] = 15;
        shot[2] = 4;
        shot[3] = charged ? 1.0f : 0.0f;
        int offset = button == kSkillB ? -20 : 15;
        fighter.Spawn(816, fighter.position.x + (Cos(-shot[0]) * 70 + offset) * fighter.direction,
                      fighter.position.y + Sin(-shot[0]) * 70 + 100, fighter.direction, 1, shot, 4);
    }
    fighter.PlayCharacterSound(11);
    PayForSkill(fighter);
    if (pattern == kUpward) {
        float shot[4];
        shot[0] = button == kSkillB ? -90.0f : -70.0f;
        shot[1] = button == kSkillB ? 15.0f : 20.0f;
        shot[2] = 0;
        shot[3] = charged ? 1.0f : 0.0f;
        fighter.Spawn(821, fighter.position.x + 90 * fighter.direction, fighter.position.y + 160,
                      fighter.direction, 1, shot, 4);
    }
}

__forceinline void KnifeSkill(Sakuya& fighter, SkillButton button, KnifePattern pattern) {
    fighter.CheckLedge();
    fighter.skill_index = pattern == kSpread ? 1 : pattern == kReturn ? 5 : 9;
    if (!fighter.input.buttons[button]) {
        fighter.charging = 0;
    }
    if (pattern == kSpread) {
        if (fighter.action_data[0] == 1) {
            SpreadWave(fighter, button, false);
        }
        if (fighter.action_data[0] == 2) {
            SpreadWave(fighter, button, true);
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 4) && fighter.charging) {
            fighter.NextSequence();
            fighter.CreateEffect(62, fighter.position.x + 15 * fighter.direction,
                                 fighter.position.y + 90, fighter.direction, 1);
            return;
        }
        if (EnteredFrame(fighter, 5)) {
            ThrowKnife(fighter, button, pattern, false);
        }
    }
    if (fighter.sequence == 1 && EnteredFrame(fighter, 2)) {
        ThrowKnife(fighter, button, pattern, true);
    }
}

__forceinline void StraightKnife(Sakuya& fighter, float (&shot)[3], float angle, int speed) {
    shot[0] = angle;
    shot[1] = speed * fighter.action_values[0];
    fighter.Spawn(812, fighter.position.x + (Cos(-shot[0]) * 200 - 100) * fighter.direction,
                  fighter.position.y + Sin(-shot[0]) * 200 + 100, fighter.direction, 1, shot, 3);
}

__forceinline void StraightRow(Sakuya& fighter, SkillButton button, int side, float (&shot)[3]) {
    StraightKnife(fighter, shot, side * (button == kSkillB ? 2.0f : 3.0f), 30);
    StraightKnife(fighter, shot, side * (button == kSkillB ? 5.0f : 8.0f), 27);
    StraightKnife(fighter, shot, side * (button == kSkillB ? 5.5f : 10.0f), 24);
    StraightKnife(fighter, shot, side * (button == kSkillB ? 4.0f : 11.0f), 21);
}

__forceinline void StraightKnives(Sakuya& fighter, SkillButton button) {
    float shot[3];
    shot[2] = 0;
    fighter.action_values[0] = 1;
    if (fighter.skill_levels[2] >= 2) {
        fighter.action_values[0] = 1.15f;
    }
    if (fighter.skill_levels[2] >= 4) {
        fighter.action_values[0] = 1.3f;
    }
    StraightRow(fighter, button, 1, shot);
    StraightRow(fighter, button, -1, shot);
}

// Set the shared launch speed on the first knife of each pattern.
__forceinline void CurvedKnife(Sakuya& fighter, float (&shot)[4], float angle, float curve) {
    shot[0] = angle;
    if (angle == 3 || angle == 45) {
        shot[1] = 25;
    }
    shot[3] = curve;
    fighter.Spawn(822, fighter.position.x + (Cos(-shot[0]) * 100 - 100) * fighter.direction,
                  fighter.position.y + Sin(-shot[0]) * 100 + 100, fighter.direction, 1, shot, 4);
}

__forceinline void CurvedKnives(Sakuya& fighter, ShotStance stance, SkillButton button) {
    float shot[4];
    shot[2] = 0;
    if (button == kSkillB) {
        CurvedKnife(fighter, shot, 3, 0.8f);
        CurvedKnife(fighter, shot, 1, 0.4f);
        CurvedKnife(fighter, shot, -1, -0.4f);
        CurvedKnife(fighter, shot, -3, -0.8f);
    } else {
        CurvedKnife(fighter, shot, 45, stance == kGroundShot ? -1.8f : -1.2f);
        CurvedKnife(fighter, shot, 25, stance == kGroundShot ? -0.9f : -0.6f);
        CurvedKnife(fighter, shot, -25, stance == kGroundShot ? 0.9f : 0.6f);
        CurvedKnife(fighter, shot, -45, stance == kGroundShot ? 1.8f : 1.2f);
    }
}

enum VolleyShape { kStraight, kCurved };

__forceinline void KnifeVolley(Sakuya& fighter, ShotStance stance,
                               SkillButton button, VolleyShape shape) {
    if (stance == kGroundShot) {
        fighter.CheckLedge();
        fighter.skill_index = shape == kCurved ? 10 : 2;
    }
    if (!fighter.input.buttons[stance == kGroundShot ? 1 : 2]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(stance == kGroundShot ? Character::kIdle : Character::kFalling);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, stance == kGroundShot ? 7 : 5)) {
            fighter.GainCardGauge(50);
            fighter.SpendSpirit(200, 120);
            fighter.collision = AttackObject::kHitContact;
            if (shape == kCurved) {
                CurvedKnives(fighter, stance, button);
            } else {
                StraightKnives(fighter, button);
            }
            fighter.PlayCharacterSound(12);
        }
        if (stance == kAirShot && EnteredFrame(fighter, 7)) {
            fighter.gravity.y = 0.5f;
        }
    }
    if (stance == kGroundShot && fighter.sequence == 1 && !fighter.frame && !fighter.charging) {
        fighter.SetSequence(0);
        fighter.frame = 7;
    }
}

__forceinline void KnifeRow(Sakuya& fighter, float (&shot)[3], int count, int radius,
                            int height, int step, float start, bool tilt) {
    for (float i = 0; i < count; i += 1.0f) {
        if (tilt) {
            shot[0] = (count - 1) * 15.0f - 30.0f * i;
        }
        fighter.Spawn(817,
            fighter.position.x +
                (Sin(start ? i * step + start : i * step) * radius - 50) * fighter.direction,
            height ? fighter.position.y + i * 40 + height : fighter.position.y + i * 40,
            fighter.direction, 1, shot, 3);
    }
}

// The random horizontal offset includes a second, zero-valued addition
// before it is mirrored. The same order is visible in action 545.
__forceinline void ScatterRow(Sakuya& fighter, float (&shot)[3], int count) {
    for (float i = 0; i < count; i += 1.0f) {
        fighter.Spawn(817,
                      fighter.position.x + (RandomRange(100) + 50.0f + 0.0f) * fighter.direction,
                      fighter.position.y + RandomRange(250), fighter.direction, 1, shot, 3);
    }
}

__forceinline void KnifeWall(Sakuya& fighter, ShotStance stance, SkillButton button) {
    if (stance == kGroundShot || fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 6;
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    if (stance == kAirShot) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding() && fighter.sequence < 4) {
            fighter.air_moves = 0;
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(4);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && fighter.frame == 1 && fighter.skill_levels[6] >= 2 &&
        fighter.frame_time >= 2) {
        fighter.NextFrame();
        return;
    }
    if (stance == kAirShot && EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        if (stance == kAirShot) {
            fighter.speed.x = -10;
            fighter.speed.y = 5;
            fighter.gravity.y = 0.5f;
        }
        fighter.GainCardGauge(50);
        if (fighter.skill_levels[6] >= 3) {
            fighter.SpendSpirit(200, 60);
        } else {
            fighter.SpendSpirit(200, 120);
        }
        fighter.collision = AttackObject::kHitContact;
        float shot[3];
        shot[0] = 0;
        shot[1] = 15;
        shot[2] = 0;
        if (button == kSkillB) {
            switch (fighter.skill_levels[6]) {
            case 1:
                KnifeRow(fighter, shot, 3, 150, 60, 45, 45, false);
                ScatterRow(fighter, shot, 2);
                break;
            case 2:
                KnifeRow(fighter, shot, 4, 150, 40, 45, 22.5f, false);
                ScatterRow(fighter, shot, 3);
                break;
            case 3:
                KnifeRow(fighter, shot, 5, 150, 0, 45, 0, false);
                ScatterRow(fighter, shot, 4);
                break;
            case 4:
                KnifeRow(fighter, shot, 6, 150, -20, 30, 0, false);
                ScatterRow(fighter, shot, 5);
                break;
            }
        } else {
            switch (fighter.skill_levels[6]) {
            case 1:
                KnifeRow(fighter, shot, 4, 150, 40, 45, 22.5f, true);
                KnifeRow(fighter, shot, 3, 120, 60, 60, 30, true);
                break;
            case 2:
                KnifeRow(fighter, shot, 5, 150, 20, 45, 0, true);
                KnifeRow(fighter, shot, 4, 120, 40, 60, 0, true);
                break;
            case 3:
                KnifeRow(fighter, shot, 6, 150, 0, 36, 0, true);
                KnifeRow(fighter, shot, 5, 120, 20, 45, 0, true);
                break;
            case 4:
                KnifeRow(fighter, shot, 7, 150, -20, 30, 0, true);
                KnifeRow(fighter, shot, 6, 120, 0, 36, 0, true);
                break;
            }
        }
        fighter.PlayCharacterSound(15);
    }
}

__forceinline void VanishTrail(Sakuya& fighter, ShotStance stance) {
    float trail[3];
    trail[0] = 10;
    trail[1] = 0;
    trail[2] = 6;
    if (stance == kGroundShot) {
        fighter.Spawn(813, fighter.position.x, fighter.position.y, fighter.direction, 1, trail, 3);
    } else {
        fighter.Spawn(813, fighter.position.x + 22 * fighter.direction, fighter.position.y + 6,
                      fighter.direction, 1, trail, 3);
    }
    trail[0] = -10;
    trail[2] = 7;
    if (stance == kGroundShot) {
        fighter.Spawn(813, fighter.position.x, fighter.position.y, fighter.direction, 1, trail, 3);
    } else {
        fighter.Spawn(813, fighter.position.x + 22 * fighter.direction, fighter.position.y + 6,
                      fighter.direction, 1, trail, 3);
    }
}

__forceinline void Reappear(Sakuya& fighter) {
    float trail[3];
    trail[0] = 0;
    trail[1] = 0;
    trail[2] = 8;
    fighter.Spawn(813, fighter.position.x, fighter.position.y + 100, fighter.direction, 1, trail,
                  3);
    trail[0] = 10;
    trail[2] = 9;
    fighter.Spawn(813, fighter.position.x, fighter.position.y, fighter.direction, 1, trail, 3);
    trail[0] = -10;
    trail[2] = 10;
    fighter.Spawn(813, fighter.position.x, fighter.position.y, fighter.direction, 1, trail, 3);
}

__forceinline void Vanish(Sakuya& fighter, ShotStance stance) {
    if (stance == kGroundShot && (!fighter.sequence || fighter.sequence == 4)) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 3;
    if (EnteredSequence(fighter, 2)) {
        fighter.speed.x = 0;
        fighter.speed.y = 0;
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 10) {
        VanishTrail(fighter, stance);
        fighter.NextSequence();
        int travel = stance == kGroundShot ? 450 : 350;
        fighter.speed.x = static_cast<float>(travel);
        fighter.speed.y = 30;
        if (fighter.skill_levels[3] >= 4) {
            fighter.speed.y = 15;
        }
        fighter.gravity.y = stance == kGroundShot ? 0.25f : 0.5f;
        fighter.PlayCharacterSound(13);
        return;
    }
    if (fighter.sequence == 3) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.NextSequence();
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    if (stance == kGroundShot) {
        AdvanceOrIdle(fighter);
    } else {
        AdvanceOrFall(fighter);
    }
    if (EnteredSequence(fighter, 3)) {
        Reappear(fighter);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 120);
        for (float i = 0; i < 6; i += 1.0f) {
            float trail[3];
            trail[0] = 0;
            trail[1] = 0;
            trail[2] = i;
            fighter.Spawn(813, fighter.position.x - 8 * fighter.direction, fighter.position.y + 115,
                          fighter.direction, 1, trail, 3);
        }
    }
    if (stance == kAirShot && EnteredSequence(fighter, 4)) {
        fighter.TurnKeepingSpeed();
    }
    if (fighter.sequence >= 3 && fighter.skill_levels[3] >= 4) {
        fighter.strike_immunity = 2;
    }
}

__forceinline void CounterRing(Sakuya& fighter, float (&shot)[3], int radius, int angle) {
    for (float i = 0; i < 20; i += 1.0f) {
        shot[0] = i * 18 + angle;
        fighter.Spawn(818, fighter.opponent->position.x + Cos(-i * 18) * radius * fighter.direction,
                      fighter.opponent->position.y + Sin(-i * 18) * radius + 100, fighter.direction,
                      1, shot, 3);
    }
}

__forceinline void FlashCounter(Sakuya& fighter) {
    float flash[3];
    flash[0] = 0;
    flash[1] = 20;
    flash[2] = 2;
    fighter.Spawn(818, fighter.position.x, fighter.position.y + 200, 1, 1, flash, 3);
    fighter.SetTimeStop(60);
    fighter.NextSequence();
    fighter.PlayCharacterSound(16);
}

__forceinline void ReleaseCounter(Sakuya& fighter) {
    float shot[3];
    shot[1] = 20;
    shot[2] = 0;
    CounterRing(fighter, shot, 300, 176);
    CounterRing(fighter, shot, 400, 184);
    fighter.PlayCharacterSound(2);
    fighter.position.x = fighter.opponent->position.x + 150 * fighter.direction;
    fighter.position.y = fighter.GroundHeight();
}

__forceinline void GroundCounter(Sakuya& fighter) {
    if (!fighter.sequence || fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 7;
    if (!fighter.sequence) {
        if (fighter.collision == AttackObject::kParried) {
            FlashCounter(fighter);
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 2)) {
        ReleaseCounter(fighter);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 1) && fighter.skill_levels[7] >= 3) {
            fighter.NextFrame();
            return;
        }
        if (EnteredFrame(fighter, 4)) {
            fighter.GainCardGauge(50);
            fighter.SpendSpirit(200, 120);
        }
    }
}

__forceinline void DashFlash(Sakuya& fighter) {
    fighter.CreateEffect(127, fighter.position.x, fighter.position.y, fighter.direction, -1);
}

__forceinline void DashClock(Sakuya& fighter, float variant) {
    fighter.GainCardGauge(50);
    fighter.SpendSpirit(200, 120);
    float shot[3];
    shot[0] = 0;
    shot[1] = 0;
    shot[2] = variant;
    fighter.Spawn(823, fighter.position.x, fighter.position.y, fighter.direction, 1, shot, 3);
    fighter.PlayCharacterSound(18);
}

} // namespace sakuya_update
