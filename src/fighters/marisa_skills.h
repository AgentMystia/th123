#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/marisa.h"
#include "fighters/marisa_update.h"

namespace marisa_update {

using namespace action_update;

__forceinline void SkillLanding(Marisa& fighter, short landing) {
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding()) {
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        fighter.SetSequence(landing);
    }
}

__forceinline void BroomRide(Marisa& fighter) {
    if (fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 0;
    if (fighter.sequence == 1) {
        if (fighter.sequence_time > 20) {
            fighter.SetAction(504);
            return;
        }
        if (fighter.sequence_time % 3 == 0) {
            float parameters[] = {
                RandomU32() % 60 + 180.0f - 30, 15, static_cast<float>(RandomU32() % 4)
            };
            fighter.Spawn(810, fighter.position.x - fighter.direction * 95,
                          fighter.position.y + 100,
                          fighter.direction, 1, parameters, 3);
        }
        if (fighter.collision != Character::kNoContact &&
            fighter.collision != Character::kHitContact &&
            fighter.collision != Character::kParried) {
            fighter.NextSequence();
            fighter.speed.x = -5;
            fighter.speed.y = 10;
            fighter.gravity.y = 0.35f;
            return;
        }
    }
    if (fighter.sequence == 2 || fighter.sequence == 3 || fighter.sequence == 4) {
        fighter.speed.y -= fighter.gravity.y;
        fighter.speed.x += 0.1f;
        if (fighter.speed.x > -1) {
            fighter.speed.x = -1;
        }
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(5);
        }
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && EnteredFrame(fighter, 8) && fighter.skill_levels[0] >= 2) {
        fighter.NextSequence();
    }
    if (EnteredSequence(fighter, 1)) {
        float parameters[] = {0, 0, 0};
        fighter.Spawn(849, fighter.position.x + fighter.direction * 109, fighter.position.y + 84,
                      fighter.direction, 1, parameters, 3);
        if (fighter.position.y == fighter.GroundHeight()) {
            fighter.CreateEffect(128, fighter.position.x + fighter.direction * 200,
                                 fighter.position.y,
                                 fighter.direction, -1);
        }
        fighter.speed.x = 20;
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.PlayCharacterSound(6);
    }
    if (EnteredSequence(fighter, 3) && fighter.skill_levels[0] >= 1) {
        fighter.NextSequence();
    }
}

template<bool angled>
__forceinline void LaunchBroom(Marisa& fighter) {
    if (fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 4;
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        SkillLanding(fighter, 3);
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.GainCardGauge(50);
        float parameters[4];
        parameters[0] = angled ? -20 : 0;
        if (angled && fighter.position.y > fighter.GroundHeight()) {
            parameters[0] = 30;
        }
        parameters[1] = 27.5f;
        if (fighter.skill_levels[4] >= 3) {
            parameters[1] = 35;
        }
        parameters[2] = 0;
        parameters[3] = 0;
        fighter.Spawn(811, fighter.position.x + fighter.direction * 109, fighter.position.y + 84,
                      fighter.direction, 1, parameters, 3);
        fighter.CreateEffect(127, fighter.position.x + fighter.direction * 200, fighter.position.y,
                             fighter.direction, -1);
        fighter.speed.x = -7.5f;
        fighter.speed.y = 10;
        fighter.gravity.y = 0.55f;
        fighter.SpendSpirit(200, 120);
        fighter.PlayCharacterSound(26);
    }
}

template<bool fast>
__forceinline void BroomSpin(Marisa& fighter) {
    if (!fast) {
        if (fighter.sequence == 4) {
            fighter.CheckLedge();
        }
        fighter.skill_index = 8;
    }
    if (fighter.sequence == 1 || fighter.sequence == 2 || fighter.sequence == 3) {
        fighter.speed.x -= 0.75f;
        if (fighter.speed.x < 2) {
            fighter.speed.x = 2;
        }
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.sequence == 1 && fighter.speed.y <= -1) {
            fighter.speed.y = -1;
        }
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(4);
            fighter.rotation.z = 0;
        }
        if (fighter.sequence == 1) {
            fighter.action_values[0] += 2;
            fighter.rotation.z -= 25;
            if (fighter.rotation.z < -1080) {
                fighter.NextSequence();
                fighter.rotation.z = 0;
                return;
            }
        }
        if (fighter.sequence == 3 && fighter.sequence_time >= 24) {
            fighter.SetAction(Character::kFalling);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        float parameters[] = {75, 0, 4};
        if (fighter.skill_levels[8] >= 4) {
            parameters[2] = 6;
        }
        fighter.Spawn(812, fighter.position.x + 0, fighter.position.y + 135, fighter.direction, 1,
                      parameters, 3);
        fighter.speed.x = fast ? 25 : 17.5f;
        fighter.speed.y = fast ? 12.5f : 11;
        fighter.gravity.y = 0.45f;
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.PlayCharacterSound(6);
        fighter.center.x = 0;
        fighter.center.y = 135;
    }
}

template<bool fast, bool enhanced>
__forceinline void RisingBroom(Marisa& fighter) {
    if (fighter.sequence == 0 || fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    fighter.skill_index = enhanced ? 5 : 1;
    if (!fast && !enhanced && !fighter.sequence && fighter.skill_levels[1] >= 1) {
        fighter.strike_immunity = 2;
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time > (enhanced && fast ? 30 : 20)) {
            fighter.NextSequence();
            if (enhanced && !fast) {
                fighter.speed.y *= 0.5f;
            }
        }
        if (fighter.sequence_time % 3 == 0) {
            float trail[3];
            trail[0] = RandomU32() % 60 + 95.0f - 30;
            const float jitter = RandomRange(enhanced ? 50 : 100) * 0.1f;
            trail[1] = jitter + (enhanced ? 5 : 10);
            trail[2] = enhanced ? 3.0f : static_cast<float>(RandomU32() % 4);
            fighter.Spawn(810, fighter.position.x + fighter.direction * 40, fighter.position.y + 51,
                          fighter.direction, 1, trail, 3);
        }
    }
    if (fighter.sequence > 0 && fighter.sequence < 4) {
        fighter.speed.y -= enhanced ? 0.55f : 0.75f;
        fighter.speed.x -= fast && !enhanced ? 0.4f : 0.5f;
        if (fighter.speed.x < 0) {
            fighter.speed.x = 0;
        }
    }
    if (fighter.sequence == 3 && fighter.IsLanding()) {
        fighter.NextSequence();
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        float parameters[3];
        parameters[0] = -85;
        parameters[1] = 0;
        if (!enhanced) {
            parameters[2] = 1;
        } else if (fast) {
#ifndef TH123_MATCH_RETAIL_LAYOUT
            // Valid levels never exceed four. Keep the highest tier as a fallback.
            parameters[2] = 4;
#endif
            if (fighter.skill_levels[5] <= 4) {
                parameters[2] = 4;
            }
            if (fighter.skill_levels[5] <= 2) {
                parameters[2] = 3;
            }
        } else {
            if (fighter.skill_levels[5] >= 4) {
                parameters[2] = 5;
            }
            if (fighter.skill_levels[5] <= 3) {
                parameters[2] = 4;
            }
            if (fighter.skill_levels[5] <= 1) {
                parameters[2] = 3;
            }
        }
        fighter.Spawn(849, fighter.position.x + fighter.direction * 61, fighter.position.y + 232,
                      fighter.direction, 1, parameters, 3);
        fighter.CreateEffect(127, fighter.position.x, fighter.position.y, fighter.direction, -1);
        fighter.PlayCharacterSound(enhanced ? 28 : 5);
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.speed.x = enhanced ? (fast ? 25 : 7) : (fast ? 15 : 12.5f);
        fighter.speed.y = fast ? (enhanced ? 20 : 25) : 17.5f;
        fighter.gravity.y = enhanced ? 0.5f : 0.6f;
        if (enhanced) {
            fighter.collision = Character::kHitContact;
        } else if (!fast) {
            fighter.strike_immunity = 0;
        }
    }
    if (enhanced && EnteredSequence(fighter, 3)) {
        fighter.collision = Character::kHitContact;
    }
}

template<bool fast>
__forceinline void UpwardShot(Marisa& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 9;
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 5)) {
        float parameters[] = {fast ? -40.0f : -70.0f, fast ? 50.0f : 30.0f, 0};
        fighter.Spawn(817, fighter.position.x + fighter.direction * (fast ? 74 : 18),
                      fighter.position.y + 164, fighter.direction, 1, parameters, 3);
        fighter.CreateEffect(127, fighter.position.x, fighter.position.y, fighter.direction, -1);
        fighter.PlayCharacterSound(30);
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.collision = Character::kHitContact;
    }
}

template<bool air, int button>
__forceinline void ChargeBottle(Marisa& fighter) {
    if (!air || fighter.sequence == 3) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(3);
            return;
        }
    }
    fighter.skill_index = 2;
    if (!fighter.input.buttons[button]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 2) {
        if (EnteredFrame(fighter, 1)) {
            fighter.GainCardGauge(50);
            fighter.SpendSpirit(200, 120);
            fighter.collision = Character::kHitContact;
            float parameters[] = {4, fighter.action_values[0] / 40, 0};
            fighter.Spawn(820, fighter.position.x + fighter.direction * 70,
                          fighter.position.y + 165,
                          fighter.direction, 1, parameters, 3);
            fighter.PlayCharacterSound(7);
        }
        if (air && EnteredFrame(fighter, 4)) {
            fighter.gravity.y = 0.5f;
        }
    }
    if (fighter.sequence == 1) {
        if (!fighter.charging || fighter.sequence_time >= 60) {
            fighter.NextSequence();
            return;
        }
        fighter.action_values[0] += button;
    }
}

template<bool fast>
__forceinline void TossBottle(Marisa& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 6;
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 120);
        fighter.collision = Character::kHitContact;
        float parameters[] = {0, fast ? 16.0f : 6.0f, 4.5f};
        fighter.Spawn(821, fighter.position.x + fighter.direction * 96, fighter.position.y + 114,
                      fighter.direction, 1, parameters, 3);
        fighter.PlayCharacterSound(7);
    }
}

template<bool fast>
__forceinline void AirTossBottle(Marisa& fighter) {
    if (fighter.sequence == 1) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 6;
    if (fighter.sequence < 1) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.SetSequence(1);
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 6)) {
        fighter.PlayCharacterSound(7);
        fighter.speed.x = -4;
        fighter.speed.y = 8;
        fighter.gravity.y = 0.5f;
        fighter.collision = Character::kHitContact;
        float parameters[] = {0, fast ? 13.0f : 3.0f, -20};
        fighter.Spawn(821, fighter.position.x + fighter.direction * 30, fighter.position.y + 62,
                      fighter.direction, 1, parameters, 3);
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
    }
}

__forceinline void ThrowAtEffectPoint(Marisa& fighter, float power, float rise) {
    float parameters[] = {power, rise, 0};
    fighter.Spawn(822, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                  fighter.position.y - fighter.attack_frame->effect_y,
                  fighter.direction, 1, parameters, 3);
}

template<bool strong>
__forceinline void ThrowFlask(Marisa& fighter) {
    fighter.CheckLedge();
    fighter.skill_index = 10;
    if (!fighter.input.buttons[1]) {
        fighter.charging = 0;
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 2 && EnteredFrame(fighter, 3)) {
        fighter.GainCardGauge(50);
        fighter.SpendSpirit(200, 120);
        fighter.collision = Character::kHitContact;
        ThrowAtEffectPoint(fighter, strong ? 7 : 3, strong ? 8 : 6);
        fighter.PlayCharacterSound(36);
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= (strong ? 10 : 4)) {
        fighter.NextSequence();
    }
}

template<bool strong>
__forceinline void AirThrowFlask(Marisa& fighter) {
    if (fighter.sequence == 1) {
        fighter.CheckLedge();
    }
    fighter.skill_index = 10;
    if (fighter.sequence < 1) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.SetSequence(1);
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 6)) {
        fighter.speed.x = -4;
        fighter.speed.y = 8;
        fighter.gravity.y = 0.5f;
        fighter.collision = Character::kHitContact;
        ThrowAtEffectPoint(fighter, strong ? 14 : 7, -8);
        if (!strong) {
            fighter.PlayCharacterSound(36);
        }
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        if (strong) {
            fighter.PlayCharacterSound(36);
        }
    }
}

template<bool air>
__forceinline bool LandStream(Marisa& fighter, char skill) {
    if (!air || fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    fighter.skill_index = skill;
    if (air) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding() && fighter.sequence < 5) {
            fighter.SetSequence(5);
            fighter.air_moves = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return true;
        }
    }
    return false;
}

template<bool air>
__forceinline void SpreadStar(Marisa& fighter, int spread) {
    float parameters[] = {fighter.aim_angle + Sin(fighter.action_values[0]) * spread,
                          15, static_cast<float>(RandomRange(4))};
    fighter.Spawn(825, fighter.position.x + fighter.direction * 44, fighter.position.y + 85,
                  fighter.direction, 1, parameters, 3);
    fighter.PlayCharacterSound(9);
    if (!air) {
        fighter.CreateEffect(129, fighter.position.x, fighter.position.y, fighter.direction, -1);
    }
}

__forceinline void StreamFlash(Marisa& fighter, short id, int x, int y) {
    float parameters[] = {0, 0, 4};
    fighter.Spawn(id, fighter.position.x - fighter.direction * x, fighter.position.y + y,
                  fighter.direction, 1, parameters, 3);
}

template<bool air, int button>
__forceinline void StarStream(Marisa& fighter) {
    if (LandStream<air>(fighter, 3)) {
        return;
    }
    if (fighter.sequence == 0 || (fighter.sequence == 1 && fighter.sequence_time <= 9)) {
        if (!fighter.input.buttons[button]) {
            fighter.charging = 0;
        }
    }
    if (fighter.action_data[0] > 0 &&
        (fighter.sequence == 2 || fighter.sequence == 3 || fighter.sequence == 4)) {
        if (fighter.action_data[0] % 4 == 1) {
            fighter.collision = Character::kHitContact;
            if (fighter.charging == 1 && fighter.action_data[1] <= 8) {
                SpreadStar<air>(fighter, button == 1 ? 20 : 30);
            } else if (fighter.action_data[1] <= 4) {
                SpreadStar<air>(fighter, button == 1 ? 20 : 30);
            }
            // Alternate sides of the aim line, widening by 30 degrees per pair.
            if (!air && button == 2) {
                ++fighter.action_data[1];
            }
            fighter.action_values[0] += 30 - 60 * (fighter.action_values[0] < 0);
            fighter.action_values[0] = -fighter.action_values[0];
            if (air || button == 1) {
                ++fighter.action_data[1];
            }
        }
        ++fighter.action_data[0];
    }
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 1) {
        int release = 4;
        if (!air && (button == 2 || fighter.skill_levels[3] >= 1)) {
            release = 2;
        }
        if (fighter.sequence_time >= release && fighter.sequence_time <= 10) {
            if (!fighter.charging) {
                fighter.NextSequence();
                return;
            }
            if (fighter.sequence_time == 10) {
                fighter.CreateEffect(62, fighter.position.x - fighter.direction * 23,
                                     fighter.position.y + (air ? 107 : 95), fighter.direction, 1);
            }
        }
        if (fighter.sequence_time >= 25) {
            fighter.NextSequence();
            return;
        }
    }
    if (EnteredSequence(fighter, 1)) {
        StreamFlash(fighter, 825, air ? 23 : 24, air ? 107 : 95);
    }
    if (fighter.sequence == 2 && fighter.frame == 2 && !fighter.frame_time) {
        fighter.action_data[0] = 1;
        fighter.SpendSpirit(200, 120);
        fighter.GainCardGauge(50);
        fighter.TrackOpponent(10, -10);
    }
    if (fighter.sequence == 3) {
        int delay = 10;
        if (fighter.skill_levels[3] >= 1) {
            delay = 7;
        }
        if (fighter.skill_levels[3] >= 4) {
            delay = 4;
        }
        if ((fighter.sequence_time > delay &&
            !fighter.charging) || fighter.sequence_time > delay + 10) {
            fighter.NextSequence();
            return;
        }
    }
    if (air && fighter.sequence == 4 && EnteredFrame(fighter, 5)) {
        fighter.gravity.y = 0.6f;
    }
}

template<bool air, int button>
__forceinline void AimedStream(Marisa& fighter) {
    if (LandStream<air>(fighter, 7)) {
        return;
    }
    if (fighter.sequence < 2 && !fighter.input.buttons[button]) {
        fighter.charging = 0;
    }
    if (fighter.sequence == 2 && fighter.frame == 2 && !fighter.frame_time) {
        fighter.GainCardGauge(50);
        fighter.collision = Character::kHitContact;
        fighter.PlayCharacterSound(29);
        Aim(fighter, -10, 10);
        fighter.PlayCharacterSound(4);
        fighter.SpendSpirit(200, 120);
        float parameters[] = {1.75f, fighter.skill_levels[7] * (air ? 5.0f : 10.0f) + 25, 10};
        if (fighter.skill_levels[7] <= 3) {
            parameters[0] = 1.5f;
        } else {
            parameters[2] = 10;
        }
        // The retail action still tests the variant flag, even though both
        // variants now launch the same projectile with the same parameters.
        if (fighter.action_data[4] == 1) {
            fighter.Spawn(826, fighter.position.x + fighter.direction * 44,
                          fighter.position.y + (air ? 104 : 85),
                          fighter.direction, 1, parameters, 3);
        } else {
            fighter.Spawn(826, fighter.position.x + fighter.direction * 44,
                          fighter.position.y + (air ? 104 : 85),
                          fighter.direction, 1, parameters, 3);
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        StreamFlash(fighter, 826, air ? 48 : 24, air ? 104 : 95);
    }
    if (air && EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 8 &&
        (!fighter.charging || fighter.sequence_time > 25)) {
        fighter.NextSequence();
    }
    if (fighter.sequence == 3 && fighter.sequence_time > 40) {
        fighter.NextSequence();
    }
    if (air && fighter.sequence == 4 && EnteredFrame(fighter, 5)) {
        fighter.gravity.y = 0.6f;
    }
}

template<bool air, bool wide>
__forceinline void EmitFan(Marisa& fighter, float* parameters) {
    fighter.Spawn(827, fighter.position.x + fighter.direction * 44, fighter.position.y + 85,
                  fighter.direction, 1, parameters, 3);
    for (float i = 0; i < 3; ++i) {
        parameters[1] = i * 5 + (wide ? 20 : 10);
        parameters[2] = fighter.skill_levels[11] <= 3 ? 0.0f : 6.0f;
        fighter.Spawn(827, fighter.position.x + fighter.direction * (air ? 48 : 44),
                      fighter.position.y + (air ? 104 : 85), fighter.direction, 1, parameters, 3);
    }
    for (float i = 0; i < 3; ++i) {
        parameters[1] = -i * 5 - (wide ? 20 : 10);
        parameters[2] = fighter.skill_levels[11] <= 3 ? 0.0f : 6.0f;
        fighter.Spawn(827, fighter.position.x + fighter.direction * (air ? 48 : 44),
                      fighter.position.y + (air ? 104 : 85), fighter.direction, 1, parameters, 3);
    }
}

template<bool air, bool wide>
__forceinline void FanStream(Marisa& fighter) {
    if (LandStream<air>(fighter, 11)) {
        return;
    }
    if (fighter.sequence < 2 && !fighter.input.buttons[2]) {
        fighter.charging = 0;
    }
    if (fighter.sequence == 2 && fighter.frame == 2 && !fighter.frame_time) {
        fighter.GainCardGauge(50);
        fighter.collision = Character::kHitContact;
        fighter.PlayCharacterSound(34);
        fighter.SpendSpirit(200, 120);
        float parameters[] = {wide ? 45.0f : 30.0f, 0, 4};
        // As in AimedStream, the two original variants have the same payload.
        if (fighter.action_data[4] == 1) {
            EmitFan<air, wide>(fighter, parameters);
        } else {
            EmitFan<air, wide>(fighter, parameters);
        }
    }
    AdvanceOrIdle(fighter);
    if (air && EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (fighter.sequence == 1 && fighter.sequence_time > 2) {
        fighter.NextSequence();
    }
    if (fighter.sequence == 3 && fighter.sequence_time > (wide ? 20 : 10)) {
        fighter.NextSequence();
    }
    if (air && fighter.sequence == 4 && EnteredFrame(fighter, 5)) {
        fighter.gravity.y = 0.6f;
    }
}

__forceinline void ScatterGroundStars(Marisa& fighter) {
    if (fighter.action_data[0] > 0 && fighter.frame < 7 && fighter.action_data[0] < 12) {
        fighter.action_data[2] = static_cast<short>(RandomU32() % 35);
        float parameters[] = {static_cast<float>(-20 - fighter.action_data[2]),
                              static_cast<float>(static_cast<short>(RandomU32() % 5 + 10)), 0};
        fighter.Spawn(807,
                      fighter.position.x + (fighter.action_data[0] + 1) * fighter.direction * 20,
                      fighter.position.y, fighter.direction, 1, parameters, 3);
        parameters[0] = static_cast<float>(RandomU32() % 360);
        parameters[1] = 0;
        parameters[2] = 1;
        fighter.Spawn(801,
                      fighter.position.x + (fighter.action_data[0] + 1) * fighter.direction * 20,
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

} // namespace marisa_update
