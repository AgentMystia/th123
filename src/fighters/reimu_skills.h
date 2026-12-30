#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/reimu.h"
#include "fighters/reimu_shots.h"

#include <cmath>

extern "C" __declspec(noinline) float __cdecl sqrtf(float);

namespace reimu_update {

using namespace action_update;

template<bool air>
__forceinline void ChargeFlash(Reimu& fighter) {
    if (air) {
        fighter.CreateEffect(62, fighter.position.x - fighter.direction * 35,
                             fighter.position.y + 135, fighter.direction, 1);
    } else {
        fighter.CreateEffect(62, fighter.position.x + fighter.direction * 65,
                             fighter.position.y + 55, fighter.direction, 1);
    }
}

// Consecutive objects in a fan share the same three parameter slots.
template<bool air>
__forceinline void FanShot(Reimu& fighter, short id, float* parameters, float angle, float speed) {
    parameters[0] = angle;
    parameters[1] = speed;
    parameters[2] = 0;
    fighter.Spawn(id, fighter.position.x + fighter.direction * (air ? 50 : 114),
                  fighter.position.y + (air ? 108 : 96), fighter.direction, 1, parameters, 3);
}

template<bool air>
__forceinline void TwinFan(Reimu& fighter, short id) {
    float parameters[3];
    FanShot<air>(fighter, id, parameters, 20, 15);
    FanShot<air>(fighter, id, parameters, -20, 15);
}

template<bool air>
__forceinline void ExpandingFan(Reimu& fighter, int limit) {
    for (int angle = 20; angle < limit; angle += 20) {
        float parameters[3];
        FanShot<air>(fighter, 810, parameters, static_cast<float>(angle), 15);
    }
    for (int angle = -20; angle > -limit; angle -= 20) {
        float parameters[3];
        FanShot<air>(fighter, 810, parameters, static_cast<float>(angle), 15);
    }
}

template<bool air, bool heavy>
__forceinline void FastFan(Reimu& fighter) {
    const float bonus = fighter.skill_levels[4] - 1.0f;
    if (fighter.action_data[3] == 0) {
        float parameters[3];
        FanShot<air>(fighter, 811, parameters, 10, bonus + (heavy ? 28 : 23));
        FanShot<air>(fighter, 811, parameters, 0, bonus + (heavy ? 30 : 25));
        FanShot<air>(fighter, 811, parameters, -10, bonus + (heavy ? 28 : 23));
    }
    if (fighter.action_data[3] == 1) {
        float parameters[3];
        FanShot<air>(fighter, 811, parameters, 15, bonus + (heavy ? 30 : 25));
        FanShot<air>(fighter, 811, parameters, 5, bonus + (heavy ? 32 : 27));
        FanShot<air>(fighter, 811, parameters, -5, bonus + (heavy ? 32 : 27));
        // Only the grounded C version omits the level bonus on the last shot.
        FanShot<air>(fighter, 811, parameters, -15,
                     heavy && !air ? 30.0f : bonus + (heavy ? 30 : 25));
    }
    if (fighter.action_data[3] == 2) {
        float parameters[3];
        FanShot<air>(fighter, 811, parameters, 20, bonus + (heavy ? 31 : 26));
        FanShot<air>(fighter, 811, parameters, 10, bonus + (heavy ? 32 : 27));
        FanShot<air>(fighter, 811, parameters, 0, bonus + (heavy ? 34 : 29));
        FanShot<air>(fighter, 811, parameters, -10, bonus + (heavy ? 32 : 27));
        FanShot<air>(fighter, 811, parameters, -20, bonus + (heavy ? 31 : 26));
    }
}

template<bool air>
__forceinline void WideFan(Reimu& fighter, int count) {
    float parameters[3];
    if (count == 3) {
        FanShot<air>(fighter, 812, parameters, 30, 15);
        FanShot<air>(fighter, 812, parameters, 0, 15);
        FanShot<air>(fighter, 812, parameters, -30, 15);
    } else if (count == 4) {
        FanShot<air>(fighter, 812, parameters, 45, 15);
        FanShot<air>(fighter, 812, parameters, 15, 15);
        FanShot<air>(fighter, 812, parameters, -15, 15);
        FanShot<air>(fighter, 812, parameters, -45, 15);
    } else {
        FanShot<air>(fighter, 812, parameters, 60, 15);
        FanShot<air>(fighter, 812, parameters, 30, 15);
        FanShot<air>(fighter, 812, parameters, 0, 15);
        FanShot<air>(fighter, 812, parameters, -30, 15);
        FanShot<air>(fighter, 812, parameters, -60, 15);
    }
}

template<int skill, bool air, bool heavy>
__forceinline void FireFan(Reimu& fighter) {
    fighter.SpendSpirit(200, 120);
    fighter.collision = AttackObject::kHitContact;
    fighter.GainCardGauge(50);
    fighter.PlayCharacterSound(skill == 4 ? 2 : 4);
    if (skill == 0) {
        if (fighter.action_data[3] == 0) {
            TwinFan<air>(fighter, 810);
        }
        if (fighter.action_data[3] == 1) {
            ExpandingFan<air>(fighter, 60);
        }
        if (fighter.action_data[3] == 2) {
            ExpandingFan<air>(fighter, 80);
        }
    } else if (skill == 4) {
        FastFan<air, heavy>(fighter);
    } else {
        if (fighter.action_data[3] == 0) {
            if (heavy) {
                WideFan<air>(fighter, 3);
            } else {
                TwinFan<air>(fighter, 812);
            }
        }
        if (fighter.action_data[3] == 1) {
            WideFan<air>(fighter, heavy ? 4 : 3);
        }
        if (fighter.action_data[3] == 2) {
            WideFan<air>(fighter, heavy ? 5 : 4);
        }
    }
}

template<int skill, bool air, bool heavy>
__forceinline void ChargeFan(Reimu& fighter) {
    if (!air || fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    fighter.skill_index = skill;
    if (fighter.sequence <= 1 && !fighter.input.buttons[heavy ? 2 : 1]) {
        fighter.charging = 0;
    }
    if (air && fighter.sequence < 5) {
        if (fighter.sequence == 4) {
            fighter.gravity.y = 0.6f;
            fighter.speed.y -= fighter.gravity.y;
        }
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(5);
            return;
        }
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, air ? 1 : 2)) {
        FireFan<skill, air, heavy>(fighter);
    }
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 1) {
        const int threshold = skill == 0 ? (10 - fighter.skill_levels[0]) * 3 : 20;
        if (fighter.sequence_time > threshold && !fighter.action_data[3]) {
            fighter.action_data[3] = 1;
            ChargeFlash<air>(fighter);
        }
        if (fighter.sequence_time > (skill == 0 ? threshold + 30 : 60)) {
            if (heavy || skill != 0) {
                fighter.action_data[3] = 2;
                ChargeFlash<air>(fighter);
            }
            fighter.charging = 0;
        }
        const int minimum = heavy ? (skill == 4 ? 12 : 8) : 0;
        if (!fighter.charging && ((!heavy && skill != 0) || fighter.sequence_time >= minimum)) {
            fighter.NextSequence();
        }
    }
    // The aerial fast fan waits one extra ten-frame interval at every tier.
    const int recovery = air && skill == 4 ? 2 : 1;
    if (fighter.sequence == 3 && fighter.sequence_time > (fighter.action_data[3] + recovery) * 10) {
        fighter.NextSequence();
    }
}

__forceinline void PayForSkill(Reimu& fighter) {
    fighter.SpendSpirit(200, 120);
    fighter.GainCardGauge(50);
}

__forceinline void Seal(Reimu& fighter, bool air, float* shot) {
    fighter.Spawn(815, fighter.position.x + (air ? 43 : 114) * fighter.direction,
                  fighter.position.y + (air ? 107 : 96), fighter.direction, 1, shot, 3);
}

// The speed is measured to a point five units past the aiming point.
__forceinline void SpreadSeals(Reimu& fighter, bool air, bool heavy) {
    if (!air || fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 1;
    if (air && fighter.sequence < 5) {
        if (fighter.sequence == 4) {
            fighter.gravity.y = 0.6f;
            fighter.speed.y -= fighter.gravity.y;
        }
        if (fighter.IsLanding()) {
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
        float shot[] = {0, heavy ? 25.0f : 12.0f, 0};
        Seal(fighter, air, shot);
        float near_x = heavy ? 330.0f : 135.0f;
        float far_x = heavy ? 420.0f : 225.0f;
        shot[0] = Atan2(135, near_x);
        shot[1] = sqrtf(near_x * near_x + 140 * 140) / 15;
        shot[2] = 2;
        Seal(fighter, air, shot);
        shot[0] = Atan2(-135, near_x);
        shot[1] = sqrtf(near_x * near_x + 140 * 140) / 15;
        Seal(fighter, air, shot);
        shot[0] = Atan2(-115, far_x);
        shot[1] = sqrtf(far_x * far_x + 120 * 120) / 15;
        Seal(fighter, air, shot);
        shot[0] = Atan2(115, far_x);
        shot[1] = sqrtf(far_x * far_x + 120 * 120) / 15;
        Seal(fighter, air, shot);
        fighter.PlayCharacterSound(21);
    }
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 1 && fighter.sequence_time > 0) {
        fighter.NextSequence();
    }
}

__forceinline void HorizontalPair(Reimu& fighter, float* parameters) {
    parameters[0] = 0;
    parameters[1] = 0;
    parameters[2] = 0;
    fighter.Spawn(816, fighter.opponent->position.x - fighter.direction * 50,
                  fighter.opponent->position.y + 125, fighter.direction, 1, parameters, 3);
    fighter.Spawn(816, fighter.opponent->position.x + fighter.direction * 50,
                  fighter.opponent->position.y + 125, -fighter.direction, 1, parameters, 3);
}

__forceinline void VerticalPair(Reimu& fighter, float* parameters) {
    parameters[0] = 90;
    parameters[1] = 30;
    parameters[2] = 4;
    fighter.Spawn(816, fighter.opponent->position.x, fighter.opponent->position.y + 50,
                  fighter.direction, 1, parameters, 3);
    parameters[0] = -90;
    fighter.Spawn(816, fighter.opponent->position.x, fighter.opponent->position.y + 150,
                  fighter.direction, 1, parameters, 3);
}

template<bool air, bool vertical>
__forceinline void SurroundOpponent(Reimu& fighter) {
    fighter.skill_index = 5;
    if (fighter.sequence == 1 && fighter.sequence_time > 10) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 2 && fighter.sequence_time > 50) {
        if (air) {
            fighter.gravity.y = 0.5f;
        }
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 7)) {
        PayForSkill(fighter);
        fighter.collision = AttackObject::kHitContact;
        float parameters[3];
        if (vertical) {
            VerticalPair(fighter, parameters);
            if (fighter.skill_levels[5] >= 4) {
                HorizontalPair(fighter, parameters);
            }
        } else {
            HorizontalPair(fighter, parameters);
            if (fighter.skill_levels[5] >= 4) {
                VerticalPair(fighter, parameters);
            }
        }
        fighter.PlayCharacterSound(5);
    }
    if (air && vertical && EnteredSequence(fighter, 3)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void PlaceBarrier(Reimu& fighter, bool forward) {
    fighter.CheckLedge();
    fighter.skill_index = 9;
    if (fighter.sequence == 1 && fighter.sequence_time >= 18) {
        fighter.NextSequence();
        return;
    }
    if (fighter.Advance()) {
        fighter.SetAction(forward ? Character::kCrouching : Character::kIdle);
    }
    if (EnteredSequence(fighter, 1)) {
        PayForSkill(fighter);
        fighter.collision = AttackObject::kHitContact;
        float parameters[] = {0, forward ? 20.0f : 0.0f, forward ? 9.0f : 0.0f};
        fighter.Spawn(817, fighter.position.x + (forward ? 50 : 10) * fighter.direction,
                      fighter.position.y - 10, fighter.direction, -1, parameters, 3);
        fighter.PlayCharacterSound(15);
    }
}

__forceinline void Vanish(Reimu& fighter) {
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 4)) {
            fighter.center.x = 0;
            fighter.center.y = 100;
            fighter.scale.x = 1;
            fighter.scale.y = 1;
            fighter.channels.alpha = 255;
            fighter.channels.red = 255;
            fighter.channels.green = 255;
            fighter.channels.blue = 255;
            fighter.PlayCharacterSound(6);
        }
        if (fighter.frame > 3) {
            if (fighter.scale.x > 0) {
                fighter.scale.x -= 0.1f;
                fighter.scale.y += 0.2f;
            }
            if (fighter.channels.alpha > 25) {
                fighter.channels.alpha -= 25;
            }
        }
    }
}

__forceinline void ShowFighter(Reimu& fighter) {
    fighter.scale.x = 1;
    fighter.scale.y = 1;
    fighter.channels.alpha = 255;
}

__forceinline void Reappear(Reimu& fighter) {
    if (fighter.scale.x < 1) {
        fighter.scale.x += 0.1f;
        fighter.scale.y -= 0.2f;
        fighter.channels.alpha += 25;
    } else {
        ShowFighter(fighter);
    }
}

__forceinline void DivingKick(Reimu& fighter) {
    if (fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 2;
    Vanish(fighter);
    if (fighter.sequence == 2) {
        if (fighter.frame < 5) {
            Reappear(fighter);
        }
        if (fighter.frame < 7) {
            fighter.speed.y -= 0.7f;
        }
    }
    if (fighter.sequence == 3 && fighter.IsLanding()) {
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 2)) {
        fighter.SpendSpirit(200, 120);
        fighter.position.x = fighter.opponent->position.x - fighter.direction * 180;
        fighter.position.y = 200;
        fighter.speed.x = 6;
        fighter.speed.y = 8;
        fighter.PlayCharacterSound(6);
    }
    if (EnteredSequence(fighter, 3)) {
        float parameters[] = {0, 0, 3};
        fighter.Spawn(820, fighter.position.x, fighter.position.y, fighter.direction, 1, parameters, 3);
    }
    if (fighter.sequence == 2 && fighter.frame == 5) {
        if (fighter.skill_levels[2] >= 1 && fighter.frame_time >= 4) {
            fighter.NextFrame();
            return;
        }
        if (fighter.skill_levels[2] >= 3 && fighter.frame_time >= 2) {
            fighter.NextFrame();
            return;
        }
    }
    if (fighter.sequence == 2 && fighter.frame == 7 && !fighter.frame_time) {
        fighter.speed.x = 7.5f;
        fighter.speed.y = -24;
        fighter.GainCardGauge(50);
    }
}

__forceinline void RenewKick(Reimu& fighter) {
    if (fighter.collision != AttackObject::kNoContact && ++fighter.action_data[2] > 5) {
        fighter.collision = AttackObject::kNoContact;
        fighter.action_data[2] = 0;
    }
}

__forceinline void SlidingKick(Reimu& fighter) {
    if (fighter.sequence == 3 || fighter.sequence == 4 || fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 2;
    Vanish(fighter);
    if (fighter.sequence == 2) {
        fighter.speed.y -= 1;
        Reappear(fighter);
        if (fighter.IsLanding()) {
            ShowFighter(fighter);
            fighter.position.y = fighter.GroundHeight();
            fighter.speed.y = 0;
            fighter.SetSequence(3);
            float parameters[] = {0, 0, 0};
            fighter.Spawn(820, fighter.position.x, fighter.position.y,
                          fighter.direction, 1, parameters, 3);
        }
    }
    if (fighter.sequence == 3) {
        RenewKick(fighter);
        if (fighter.sequence_time >= 8) {
            fighter.NextSequence();
            fighter.collision_limit = 1;
        }
    }
    if (fighter.sequence == 4) {
        RenewKick(fighter);
    }
    if (fighter.sequence > 3) {
        BrakeForward(fighter, 0.8f);
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SpendSpirit(200, 120);
        fighter.position.x += fighter.direction * 100;
        fighter.position.y = 50;
        fighter.speed.x = 12.5f;
        fighter.speed.y = 6;
        fighter.PlayCharacterSound(6);
        fighter.GainCardGauge(50);
    }
}

__forceinline void WarpVolley(Reimu& fighter, bool back, bool first) {
    fighter.PlayCharacterSound(14);
    if (first) {
        fighter.GainCardGauge(50);
    }
    float parameters[3];
    for (int i = 0; i <= 5; ++i) {
        parameters[0] = back ? 40 - i * 9.0f : 30 + i * 9.0f;
        parameters[1] = 25;
        parameters[2] = 0;
        fighter.Spawn(821,
                      fighter.position.x + fighter.direction * 50 * Cos(-parameters[0]),
                      fighter.position.y + Sin(-parameters[0]) * 50 + 100,
                      fighter.direction, 1, parameters, 3);
    }
    if (first) {
        parameters[0] = 0;
        parameters[1] = 0;
        parameters[2] = 4;
        fighter.Spawn(821, fighter.position.x, fighter.position.y + 100, fighter.direction,
                      1, parameters, 3);
        fighter.collision = AttackObject::kHitContact;
    }
}

__forceinline void WarpShot(Reimu& fighter, bool back) {
    if (fighter.sequence == 6) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 6;
    Vanish(fighter);
    if (fighter.sequence == 2 && fighter.frame < 5) {
        Reappear(fighter);
    }
    if (fighter.sequence >= 2 && fighter.sequence <= 5) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(6);
            return;
        }
    }
    if (fighter.sequence == 3) {
        if (fighter.sequence_time >= 8) {
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time == 6 && fighter.skill_levels[6] >= (back ? 3 : 2)) {
            WarpVolley(fighter, back, false);
        }
    }
    if (fighter.sequence == 4 && fighter.sequence_time == 4 && fighter.skill_levels[6] >= 4) {
        WarpVolley(fighter, back, false);
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 2)) {
        fighter.SpendSpirit(200, 120);
        if (back) {
            fighter.position.x -= fighter.direction * 320;
        }
        fighter.position.y += 150;
        if (fighter.position.y > 350) {
            fighter.position.y = 350;
        }
        fighter.speed.x = back ? -5.0f : 5.0f;
        fighter.speed.y = 10;
        fighter.gravity.y = 0.5f;
        fighter.PlayCharacterSound(6);
        float parameters[] = {0, 0, 3};
        fighter.Spawn(821, fighter.position.x, fighter.position.y + 100, fighter.direction,
                      -1, parameters, 3);
    }
    if (EnteredSequence(fighter, 3)) {
        WarpVolley(fighter, back, true);
    }
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kFalling);
    }
}

__forceinline void CounterRings(Reimu& fighter) {
    if (fighter.frame_time % 3 == 0) {
        if (fighter.frame_time <= 9) {
            float parameters[4];
            parameters[1] = 0;
            parameters[2] = 4;
            parameters[3] = 0;
            for (float i = 0; i < 8; ++i) {
                parameters[0] = RandomRange(45) + i * 45;
                fighter.Spawn(822,
                              fighter.position.x + Cos(parameters[0]) * (fighter.frame_time * 20) *
                                  fighter.direction,
                              fighter.position.y + Sin(parameters[0]) * (fighter.frame_time * 20) + 100,
                              fighter.direction, 1, parameters, 4);
            }
        }
        if (!fighter.frame_time) {
            float parameters[4];
            parameters[2] = 0;
            for (float i = 0; i < 5; ++i) {
                for (float j = 0; j < 5; ++j) {
                    parameters[0] = i * 72 - 90 + 162;
                    parameters[1] = j * 18 + 8;
                    parameters[3] = j + 30;
                    fighter.Spawn(822,
                                  fighter.position.x + Cos(90 - i * 72) * 250 * fighter.direction,
                                  fighter.position.y + Sin(90 - i * 72) * 250 + 100,
                                  fighter.direction, 1, parameters, 4);
                }
            }
        }
    }
}

__forceinline void KickEffect(Reimu& fighter) {
    float parameters[] = {0, 12, 0};
    fighter.Spawn(825, fighter.position.x, fighter.position.y, fighter.direction,
                  1, parameters, 3);
    fighter.PlayCharacterSound(7);
}

__forceinline void RisingKick(Reimu& fighter, bool heavy) {
    if (!fighter.sequence || fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    if (!heavy && !fighter.sequence && fighter.skill_levels[3] >= 4) {
        fighter.strike_immunity = 2;
    }
    fighter.skill_index = 3;
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
    }
    if (fighter.IsLanding() && fighter.sequence < 3) {
        fighter.Stop();
        fighter.position.y = fighter.GroundHeight();
        fighter.SetSequence(3);
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 3) && !fighter.sequence) {
        KickEffect(fighter);
    }
    if (EnteredSequence(fighter, 1)) {
        PayForSkill(fighter);
        fighter.speed.x = 4.5f;
        fighter.speed.y = heavy ? 22.5f : 14.0f;
        fighter.gravity.y = 0.75f;
    }
}

__forceinline void LaunchFollowUp(Reimu& fighter) {
    fighter.collision = AttackObject::kNoContact;
    fighter.collision_limit = 1;
    fighter.speed.y = 10;
    fighter.gravity.y = 0.5f;
}

__forceinline void SweepKick(Reimu& fighter, bool heavy) {
    if ((!fighter.sequence && fighter.frame <= 1) ||
        fighter.sequence == 1 || fighter.sequence == 2 || fighter.sequence == 3 ||
        fighter.sequence == 6 || fighter.sequence == 8) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 7;
    // The second press can be buffered just before landing.
    if (fighter.input.buttons[heavy ? 2 : 1] == 1) {
        fighter.action_data[2] = 10;
    }
    if (--fighter.action_data[2] < 0) {
        fighter.action_data[2] = 0;
    }
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding() && fighter.sequence < 1) {
        fighter.PlayCharacterSound(7);
        fighter.position.y = fighter.GroundHeight();
        fighter.gravity.y = 0;
        fighter.speed.y = 0;
        fighter.SetSequence(1);
        float parameters[] = {0, 0, 0};
        fighter.Spawn(826, fighter.position.x, fighter.position.y, fighter.direction,
                      1, parameters, 3);
    }
    if (fighter.position.y + fighter.speed.y <= fighter.GroundHeight() && fighter.speed.y < 0 &&
        (fighter.sequence == 4 || fighter.sequence == 5 || fighter.sequence == 7)) {
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        fighter.SetSequence(6);
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 8 == 0) {
            fighter.CreateEffect(128, fighter.position.x + fighter.direction * 100,
                                 fighter.position.y, fighter.direction, 1);
        }
        if (fighter.sequence_time >= 10 && fighter.action_data[2] > 0) {
            fighter.NextSequence();
            return;
        }
        if (heavy ? fighter.sequence_time > 25 : fighter.sequence_time >= 18) {
            fighter.SetSequence(8);
            return;
        }
    }
    if (fighter.sequence == 4 || fighter.sequence == 5) {
        BrakeForward(fighter, 0.25f);
    }
    if (fighter.sequence == 7) {
        BrakeForward(fighter, 0.1f);
    }
    if (fighter.sequence == 8) {
        BrakeForward(fighter, 0.4f);
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 8)) {
        fighter.SetSequence(5);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 2)) {
        fighter.speed.x = heavy ? 12.5f : 10.0f;
        fighter.speed.y = heavy ? 4.0f : 2.0f;
        fighter.gravity.y = heavy ? 0.9f : 0.75f;
        PayForSkill(fighter);
    }
    if (fighter.sequence == 4 && EnteredFrame(fighter, 4) &&
        fighter.action_data[2] > 0 && fighter.skill_levels[7] >= 4) {
        fighter.SetSequence(7);
        LaunchFollowUp(fighter);
        return;
    }
    if (fighter.sequence == 7 && EnteredFrame(fighter, 1)) {
        float parameters[] = {-75, 12, 1};
        fighter.Spawn(825, fighter.position.x + fighter.direction * 85, fighter.position.y + 117,
                      fighter.direction, 1, parameters, 3);
        fighter.PlayCharacterSound(10);
    }
    if (EnteredSequence(fighter, 4)) {
        LaunchFollowUp(fighter);
        KickEffect(fighter);
    }
    if (EnteredSequence(fighter, 7)) {
        fighter.SetAction(Character::kIdle);
    }
    if (fighter.sequence == 8 && fighter.frame == 2) {
        int delay = 8;
        if (fighter.skill_levels[7] >= 2) {
            delay = 6;
        }
        if (fighter.skill_levels[7] >= 3) {
            delay = 4;
        }
        if (fighter.frame_time >= delay) {
            fighter.NextFrame();
        }
    }
}

template<bool air, bool heavy>
__forceinline void AscendingOrb(Reimu& fighter) {
    fighter.skill_index = 11;
    if ((!air && !fighter.sequence) || fighter.sequence == 5) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding() && fighter.sequence < 5) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(5);
            return;
        }
    }
    if (fighter.sequence == 1) {
        fighter.speed.x -= 0.1f;
        if (fighter.speed.x < 2) {
            fighter.speed.x = 2;
        }
    }
    if (fighter.sequence == 2) {
        fighter.speed.x -= 0.25f;
        if (fighter.speed.x < 1) {
            fighter.speed.x = 1;
        }
        if (fighter.sequence_time >= 30) {
            fighter.gravity.y = 0.5f;
            fighter.NextSequence();
            return;
        }
    }
    if (air && fighter.sequence == 4 && fighter.sequence_time >= 8) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = heavy ? 18.5f : 12.5f;
        fighter.speed.y = air ? (heavy ? 12.5f : 12.0f) : (heavy ? 15.0f : 14.0f);
        fighter.gravity.y = 0.75f;
        if (!air) {
            SkillFlash(fighter, 1);
        }
    }
    if (EnteredSequence(fighter, 2)) {
        fighter.collision = AttackObject::kHitContact;
        PayForSkill(fighter);
        float parameters[] = {0, 1, 0};
        if (fighter.skill_levels[11] >= 3) {
            parameters[2] = 2;
        }
        fighter.Spawn(827, fighter.position.x, fighter.position.y, fighter.direction,
                      1, parameters, 3);
        fighter.PlayCharacterSound(27);
        fighter.gravity.y = 0;
    }
}

} // namespace reimu_update
