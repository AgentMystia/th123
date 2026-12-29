#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/marisa.h"
#include "fighters/spell_update.h"

namespace marisa_update {

using namespace action_update;

__forceinline void SpellFlash(Marisa& fighter, int x, int y) {
    fighter.SetTimeStop(40);
    fighter.PlayCommonSound(23);
    if (x < 0) {
        fighter.CreateEffect(115, fighter.position.x - fighter.direction * -x,
                             fighter.position.y + y,
                             fighter.direction, 1);
    } else {
        fighter.CreateEffect(115, fighter.position.x + fighter.direction * x,
                             fighter.position.y + y,
                             fighter.direction, 1);
    }
    SpendSpellCard(fighter);
}

__forceinline void SpellAtEffectPoint(Marisa& fighter) {
    fighter.SetTimeStop(40);
    fighter.PlayCommonSound(23);
    fighter.CreateEffect(115,
                         fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                         fighter.position.y - fighter.attack_frame->effect_y, fighter.direction, 1);
    SpendSpellCard(fighter);
}

__forceinline void BeamWindup(Marisa& fighter) {
    fighter.Spawn(990, fighter.position.x - fighter.direction * 80, fighter.position.y + 130,
                  fighter.direction, 1, 0, 0);
}

__forceinline void BeamPart(Marisa& fighter, short id, int x, int y, float* parameters) {
    fighter.Spawn(id, fighter.position.x + fighter.direction * x, fighter.position.y + y,
                  fighter.direction, 1, parameters, 3);
}

__forceinline void BeamLayers(Marisa& fighter, short id, int x, int y, float angle) {
    float parameters[] = {angle, 0, 0};
    BeamPart(fighter, id, x, y, parameters);
    parameters[2] = 2;
    BeamPart(fighter, id, x, y, parameters);
    parameters[2] = 4;
    BeamPart(fighter, id, x, y, parameters);
}

__forceinline void BeamDust(Marisa& fighter) {
    fighter.CreateEffect(127, fighter.position.x - fighter.direction * 100, fighter.position.y,
                         fighter.direction, -1);
}

template<bool split>
__forceinline void GroundBeam(Marisa& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(5, 2);
    if (fighter.sequence == 1) {
        if (fighter.sequence_time > (split ? 90 : 60)) {
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time % 10 == 0) {
            BeamDust(fighter);
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && fighter.frame == 2 && !fighter.frame_time) {
        SpellFlash(fighter, -23, 94);
    }
    if (EnteredSequence(fighter, 1)) {
        BeamWindup(fighter);
        fighter.PlayCharacterSound(10);
        if (split) {
            float parameters[] = {0, 2, 0};
            BeamPart(fighter, 851, 25, 87, parameters);
            parameters[1] = -2;
            BeamPart(fighter, 851, 25, 87, parameters);
            parameters[1] = 0;
            parameters[2] = 2;
            BeamPart(fighter, 851, 25, 87, parameters);
        } else {
            BeamLayers(fighter, 850, 25, 87, 0);
        }
    }
}

__forceinline void HighBeam(Marisa& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(5, 2);
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 10 == 0 && fighter.sequence_time <= 90) {
            float parameters[] = {0, 0, 5};
            BeamPart(fighter, 852, 25, 150, parameters);
            BeamDust(fighter);
        }
        if (fighter.sequence_time > 120) {
            fighter.NextSequence();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && fighter.frame == 3 && !fighter.frame_time) {
        SpellFlash(fighter, 18, 83);
    }
    if (EnteredSequence(fighter, 1)) {
        BeamWindup(fighter);
        fighter.PlayCharacterSound(11);
        BeamLayers(fighter, 852, 25, 150, 0);
    }
}

// Only the grounded recovery can run off a ledge. Preserve CheckLedge's
// transition result and refresh the background even on the falling tick.
// VC8 folds the two background updates, as in the original.
__forceinline bool CheckBeamLedge(Marisa& fighter) {
    if (fighter.sequence == 6 && fighter.CheckLedge()) {
        fighter.SetSpellBackground(5, 2);
        return true;
    }
    fighter.SetSpellBackground(5, 2);
    return false;
}

__forceinline void SteerBeam(Marisa& fighter) {
    CheckBeamLedge(fighter);
    if (fighter.sequence == 1) {
        fighter.speed.y -= fighter.gravity.y;
    }
    if (fighter.sequence == 3) {
        if (fighter.sequence_time % 10 == 0 && fighter.sequence_time <= 90) {
            float parameters[] = {fighter.action_values[0], 0, 5};
            BeamPart(fighter, 853, 30, 53, parameters);
        }
        if (fighter.direction * fighter.input.horizontal > 0 || fighter.input.vertical < 0) {
            fighter.action_values[0] -= 0.2f;
        }
        if (fighter.direction * fighter.input.horizontal < 0 || fighter.input.vertical > 0) {
            fighter.action_values[0] += 0.2f;
        }
        fighter.speed.x = Cos(180 - fighter.action_values[0]) * 3;
        fighter.speed.y = Sin(180 - fighter.action_values[0]) * 3;
        if (fighter.sequence_time > 120) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 4 || fighter.sequence == 5) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(6);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && fighter.frame == 3 && !fighter.frame_time) {
        SpellFlash(fighter, 18, 83);
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 0)) {
            fighter.speed.x = -4;
            fighter.speed.y = 23;
            fighter.gravity.y = 0.6f;
        }
        if (EnteredFrame(fighter, 9)) {
            fighter.speed.x *= 0.2f;
            fighter.speed.y *= 0.2f;
            fighter.gravity.y = 0;
            fighter.Stop();
        }
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        fighter.PlayCharacterSound(11);
        fighter.action_values[0] = 60;
        BeamLayers(fighter, 853, 30, 53, fighter.action_values[0]);
    }
    if (fighter.sequence == 4 && EnteredFrame(fighter, 1)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void SpinStarRing(Marisa& fighter) {
    if (fighter.action_values[0] <= 35) {
        fighter.action_values[0] += fighter.action_values[1];
        fighter.action_values[1] += 0.025f;
    } else {
        fighter.action_values[0] += fighter.action_values[1];
        fighter.action_values[1] -= 0.025f;
        if (fighter.action_values[1] < 0) {
            fighter.action_values[1] = 0;
        }
    }
}

__forceinline void StarRing(Marisa& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(5, 2);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        SpellAtEffectPoint(fighter);
    }
    if (fighter.sequence == 2) {
        if (EnteredFrame(fighter, 2)) {
            fighter.PlayCharacterSound(39);
            for (float i = 0; i < 5; ++i) {
                float parameters[] = {72 * i, 0, i};
                char layer = static_cast<char>(1 - 2 * (Cos(-parameters[0]) > 0));
                fighter.Spawn(854,
                              fighter.position.x +
                                  fighter.direction * fighter.attack_frame->effect_x,
                              fighter.position.y - fighter.attack_frame->effect_y,
                              fighter.direction, layer, parameters, 3);
            }
        }
        if (fighter.frame >= 2) {
            SpinStarRing(fighter);
        }
    }
    if (fighter.sequence == 3) {
        if (fighter.sequence_time >= 0) {
            SpinStarRing(fighter);
        }
        if (fighter.sequence_time >= 120) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 4 && fighter.sequence_time >= 20) {
        fighter.NextSequence();
    }
}

__forceinline void BroomCharge(Marisa& fighter) {
    if (fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    if (fighter.sequence < 2) {
        fighter.SetSpellBackground(5, 2);
    }
    if (fighter.collision == Character::kHitContact && !fighter.action_data[1]) {
        fighter.action_data[1] = 1;
        fighter.PlayCharacterSound(14);
    }
    if (fighter.sequence == 1) {
        if ((fighter.WallDirection() && fighter.collision != Character::kHitContact &&
             ((fighter.direction == 1 && fighter.position.x > 640) ||
              (fighter.direction == -1 && fighter.position.x < 640))) ||
            (!fighter.collision_limit && fighter.collision == Character::kBlocked)) {
            fighter.NextSequence();
            fighter.speed.x = -2.5f;
            fighter.speed.y = 15;
            fighter.gravity.y = 0.5f;
        }
        float parameters[] = {
            RandomU32() % 60 - 30.0f, static_cast<float>(RandomU32() % 10 + 15), 2
        };
        fighter.Spawn(810, fighter.position.x - fighter.direction * 90, fighter.position.y + 95,
                      -fighter.direction, 1, parameters, 3);
    }
    if (fighter.sequence == 2 || fighter.sequence == 3) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(4);
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 2)) {
        fighter.SetTimeStop(40);
        fighter.PlayCommonSound(23);
        SpendSpellCard(fighter);
        // This spell flash is centered horizontally. Its x calculation
        // retains the subtraction even with a zero offset.
        fighter.CreateEffect(115, fighter.position.x - 0,
                             fighter.position.y + 70, fighter.direction, 1);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.collision_limit = 20;
        fighter.speed.x = 30;
        fighter.PlayCharacterSound(13);
        float parameters[] = {0, 0, 0};
        fighter.Spawn(855, fighter.position.x,
                      fighter.position.y, fighter.direction, 1, parameters, 3);
        if (fighter.IsGrounded()) {
            fighter.CreateEffect(127, fighter.position.x, 0, fighter.direction, 1);
        }
    }
    if (fighter.sequence == 1 && !fighter.frame_time) {
        if (fighter.collision != Character::kNoContact) {
            fighter.collision = Character::kNoContact;
            fighter.speed.x = 10;
        } else {
            fighter.collision = Character::kNoContact;
            fighter.speed.x = 25;
        }
    }
}

__forceinline void CastBroomSpell(Marisa& fighter) {
    fighter.SetTimeStop(40);
    fighter.PlayCommonSound(23);
    SpendSpellCard(fighter);
    fighter.CreateEffect(115, fighter.position.x + fighter.direction * 66, fighter.position.y + 81,
                         fighter.direction, 1);
}

__forceinline void RisingCharge(Marisa& fighter) {
    if (fighter.sequence == 0 || fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    fighter.SetSpellBackground(5, 2);
    if (fighter.sequence == 1) {
        if (fighter.sequence_time > 40) {
            fighter.NextSequence();
        }
        if (fighter.sequence_time % 3 == 0) {
            float parameters[] = {
                RandomU32() % 60 + 95.0f - 30, 15, static_cast<float>(RandomU32() % 4)
            };
            fighter.Spawn(810, fighter.position.x + fighter.direction * 40, fighter.position.y + 51,
                          fighter.direction, 1, parameters, 3);
        }
        if (fighter.collision != Character::kNoContact) {
            ++fighter.action_data[0];
            if (fighter.action_data[0] > 3) {
                fighter.action_data[0] = 0;
                fighter.collision = Character::kNoContact;
            }
        }
    }
    if (fighter.sequence > 0 && fighter.sequence < 4) {
        fighter.speed.y -= 0.85f;
        fighter.speed.x -= 0.35f;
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
    if (!fighter.sequence && EnteredFrame(fighter, 3)) {
        CastBroomSpell(fighter);
    }
    if (EnteredSequence(fighter, 1)) {
        float parameters[] = {-80, 0, 2};
        fighter.Spawn(849, fighter.position.x + fighter.direction * 61, fighter.position.y + 232,
                      fighter.direction, 1, parameters, 3);
        fighter.CreateEffect(127, fighter.position.x, fighter.position.y, fighter.direction, -1);
        fighter.PlayCharacterSound(15);
        fighter.speed.x = 15;
        fighter.speed.y = 32.5f;
        fighter.gravity.y = 0.6f;
    }
}

__forceinline void Dive(Marisa& fighter) {
    if (fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    if (fighter.sequence < 3) {
        fighter.SetSpellBackground(5, 2);
    }
    if (fighter.sequence == 1 && fighter.sequence_time > 60) {
        fighter.NextSequence();
        fighter.PlayCharacterSound(16);
        float parameters[] = {0, 0, 3};
        fighter.Spawn(857, fighter.position.x - fighter.direction * 200, fighter.position.y + 275,
                      fighter.direction, 1, parameters, 3);
        parameters[2] = 4;
        fighter.Spawn(857, fighter.position.x - fighter.direction * 200, fighter.position.y + 275,
                      fighter.direction, 1, parameters, 3);
    }
    if (fighter.sequence == 2 && fighter.action_data[0] == 1) {
        fighter.NextSequence();
        fighter.Stop();
        fighter.gravity.y = 0.5f;
        fighter.position.y = 1600;
    }
    if (fighter.sequence == 3) {
        fighter.speed.y -= 0.5f;
        if (fighter.IsLanding()) {
            fighter.NextSequence();
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        float parameters[] = {0, 0, 1};
        fighter.Spawn(857, fighter.position.x,
                      fighter.position.y, fighter.direction, 1, parameters, 3);
        CastBroomSpell(fighter);
        fighter.speed.x = -30;
    }
}

template<bool air>
__forceinline void WaveStream(Marisa& fighter) {
    if (air) {
        if (fighter.sequence == 5) {
            fighter.CheckLedge();
        } else {
            fighter.SetSpellBackground(5, 2);
        }
    } else {
        fighter.CheckLedge();
        fighter.SetSpellBackground(5, 2);
    }
    if ((air || fighter.sequence < 5) && fighter.action_data[0] > 0) {
        if (fighter.sequence <= 3 && fighter.action_data[0] % 4 == 1) {
            fighter.PlayCharacterSound(19);
            float parameters[] = {Sin(fighter.action_values[0]) * 20, 10,
                                  static_cast<float>(RandomRange(4)), 0};
            fighter.Spawn(858, fighter.position.x + fighter.direction * 25,
                          fighter.position.y + (air ? 107 : 87),
                          fighter.direction, 1, parameters, 4);
        }
        if (!air) {
            ++fighter.action_data[0];
        }
        fighter.action_values[0] += 30 - 60 * (fighter.action_values[0] < 0);
        fighter.action_values[0] = -fighter.action_values[0];
        if (air) {
            ++fighter.action_data[0];
        }
    }
    if (fighter.sequence == 1 && fighter.sequence_time > 40) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 3 && fighter.sequence_time > 40) {
        fighter.NextSequence();
        return;
    }
    if (air && fighter.sequence == 4) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(5);
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(air ? Character::kFalling : Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        SpellFlash(fighter, -23, air ? 106 : 94);
    }
    if (!air && EnteredSequence(fighter, 6)) {
        SpellFlash(fighter, -25, 106);
    }
    if (fighter.sequence == 2 && fighter.frame == 2 && !fighter.frame_time) {
        fighter.action_data[0] = 1;
    }
    if (!air && fighter.sequence == 7 && fighter.frame == 2 && !fighter.frame_time) {
        fighter.action_data[0] = 1;
    }
    if (air && fighter.sequence == 4 && EnteredFrame(fighter, 5)) {
        fighter.gravity.y = 0.3f;
    }
}

__forceinline void ScatterRing(Marisa& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(5, 2);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        SpellAtEffectPoint(fighter);
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 4)) {
        fighter.PlayCharacterSound(20);
        float parameters[] = {-90, 60, 5};
        fighter.Spawn(859, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1, parameters, 3);
        fighter.CreateEffect(127, fighter.position.x + fighter.direction * 200, fighter.position.y,
                             fighter.direction, -1);
        fighter.CreateEffect(127, fighter.position.x - fighter.direction * 200, fighter.position.y,
                             -fighter.direction, -1);
        for (float i = 0; i < 18; ++i) {
            parameters[0] = i * 20 + RandomRange(10);
            parameters[1] = RandomRange(75) * 0.1f + 15;
            parameters[2] = 8;
            char layer = static_cast<char>(1 - 2 * (Sin(-parameters[0]) > 0));
            fighter.Spawn(859,
                          fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                          fighter.position.y, fighter.direction, layer, parameters, 3);
        }
    }
}

__forceinline void SpiralBlast(Marisa& fighter) {
    fighter.CheckLedge();
    if (fighter.sequence == 1) {
        float parameters[] = {
            static_cast<float>((fighter.action_data[1] * 15 + fighter.action_data[0]) * 6), 10,
            static_cast<float>(fighter.action_data[1] % 4), 0
        };
        fighter.Spawn(861, fighter.position.x + fighter.direction * 28, fighter.position.y + 185,
                      fighter.direction, 1, parameters, 4);
        ++fighter.action_data[1];
        ++fighter.action_data[0];
    }
    if (fighter.sequence == 1 && fighter.sequence_time > 60) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 5)) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (!fighter.sequence && fighter.frame == 2 && !fighter.frame_time) {
        // The first cast shortens the weather, but doesn't advance it.
        fighter.SetTimeStop(40);
        fighter.PlayCommonSound(23);
        fighter.CreateEffect(115, fighter.position.x - fighter.direction * 20,
                             fighter.position.y + 80,
                             fighter.direction, 1);
        fighter.UseCard(0, 0, 60);
        fighter.ReduceCardWeather();
    }
    if (EnteredSequence(fighter, 6)) {
        SpellFlash(fighter, -25, 106);
    }
    if (!fighter.sequence && fighter.frame == 5 && !fighter.frame_time) {
        fighter.action_data[0] = 1;
        float parameters[] = {0, 0, 4, 0};
        fighter.Spawn(861, fighter.position.x + fighter.direction * 28, fighter.position.y + 185,
                      fighter.direction, 1, parameters, 4);
        parameters[2] = 5;
        parameters[3] = 0;
        fighter.Spawn(861, fighter.position.x + fighter.direction * 28, fighter.position.y + 185,
                      fighter.direction, 1, parameters, 4);
    }
    if (fighter.sequence == 7 && fighter.frame == 2 && !fighter.frame_time) {
        fighter.action_data[0] = 1;
    }
}

__forceinline void RecoilBlast(Marisa& fighter) {
    if (fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    fighter.SetSpellBackground(5, 2);
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
        fighter.speed.x += 0.75f;
        if (fighter.speed.x > -1) {
            fighter.speed.x = -1;
        }
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(3);
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 9)) {
        SpellFlash(fighter, -23, 94);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(20);
        fighter.TrackOpponent(20, -20);
        float parameters[] = {fighter.aim_angle, 25, 0, 0};
        fighter.speed.x = -25;
        fighter.speed.y = 10;
        fighter.gravity.y = 0.5f;
        fighter.Spawn(861, fighter.position.x + fighter.direction * 73, fighter.position.y + 95,
                      fighter.direction, 1, parameters, 4);
        fighter.CreateEffect(127, fighter.position.x + fighter.direction * 200, fighter.position.y,
                             fighter.direction, -1);
    }
}

__forceinline void ScatterBottles(Marisa& fighter) {
    fighter.SetSpellBackground(5, 2);
    fighter.CheckLedge();
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        fighter.PlayCharacterSound(36);
        // Retail copies a fourth float past the three-slot array. Object
        // 862 uses speed and sequence only, so give it a zero spare slot.
#ifdef TH123_MATCH_RETAIL_LAYOUT
        float parameters[3];
#else
        float parameters[4];
        parameters[3] = 0;
#endif
        parameters[2] = 0;
        for (float i = 0; i < 5; ++i) {
            parameters[0] = RandomRange(20) * 0.1f + 2 + i * 4.5f;
            parameters[1] = i * 1.5f + 3;
            fighter.Spawn(862,
                          fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                          fighter.position.y - fighter.attack_frame->effect_y,
                          fighter.direction, 1, parameters, 4);
        }
    }
    if (EnteredSequence(fighter, 1)) {
        SpellAtEffectPoint(fighter);
    }
}

__forceinline void DropBottle(Marisa& fighter) {
    fighter.SetSpellBackground(5, 2);
    if (fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    if (fighter.sequence < 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.SetSequence(2);
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    if (fighter.sequence == 1 && fighter.sequence_time > 20) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 3)) {
            fighter.speed.x = 0;
            fighter.speed.y = 0;
            fighter.gravity.y = 0;
            SpellFlash(fighter, -46, 150);
        }
        if (EnteredFrame(fighter, 6)) {
            fighter.PlayCharacterSound(7);
            fighter.speed.x = -4;
            fighter.speed.y = 8;
            fighter.gravity.y = 0.5f;
            float parameters[] = {0, 0, 1, 0};
            fighter.Spawn(863, fighter.position.x + fighter.direction * 30, fighter.position.y + 62,
                          fighter.direction, 1, parameters, 4);
        }
    }
}

__forceinline void ThrowColumn(Marisa& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(5, 2);
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 4)) {
        SpellAtEffectPoint(fighter);
    }
    if (EnteredFrame(fighter, 7)) {
        float parameters[] = {3, 6, 0};
        fighter.Spawn(864, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1, parameters, 3);
        fighter.PlayCharacterSound(36);
    }
}

__forceinline void BeginOrbit(Marisa& fighter) {
    fighter.PlayCharacterSound(24);
    fighter.orbit_time = 600;
    fighter.orbit_mode = 0;
    float parameters[3];
    for (float i = 0; i < 4; ++i) {
        parameters[0] = 90 * i;
        parameters[1] = 0;
        parameters[2] = i + 0;
        fighter.Spawn(865, fighter.position.x,
                      fighter.position.y + 100, fighter.direction, -1, parameters, 3);
    }
    for (int angle = 0; angle < 360; angle += 45) {
        parameters[0] = angle + 30.0f + RandomRange(40);
        parameters[1] = 13;
        parameters[2] = 2;
        if (parameters[0] >= 0 && parameters[0] <= 180) {
            fighter.Spawn(848, fighter.position.x,
                          fighter.position.y, fighter.direction, 1, parameters, 3);
        } else {
            fighter.Spawn(848, fighter.position.x,
                          fighter.position.y, fighter.direction, -1, parameters, 3);
        }
    }
}

__forceinline void OrbitSpell(Marisa& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(5, 2);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(Character::kIdle);
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 3)) {
            SpellFlash(fighter, -36, 83);
        }
        if (EnteredFrame(fighter, 7)) {
            BeginOrbit(fighter);
        }
    }
    if (fighter.sequence == 1) {
        if (EnteredFrame(fighter, 3)) {
            SpellFlash(fighter, 61, 95);
        }
        if (EnteredFrame(fighter, 5)) {
            fighter.PlayCharacterSound(24);
            fighter.orbit_mode = 50;
            fighter.TrackOpponent(20, -20);
            float parameters[] = {fighter.aim_angle, 15, 22};
            fighter.Spawn(865, fighter.position.x, fighter.position.y + 100,
                          fighter.direction, -1, parameters, 3);
            fighter.orbit_center.x = fighter.position.x;
            fighter.orbit_center.y = fighter.position.y + 100;
        }
    }
}

__forceinline void FinalBeam(Marisa& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(5, 2);
    if (fighter.sequence == 1 && fighter.sequence_time >= 45) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 4 && fighter.sequence_time >= 90) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 5 && fighter.sequence_time >= 40) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 4)) {
        BeamWindup(fighter);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 3)) {
            SpellFlash(fighter, -16, 100);
        }
        if (EnteredFrame(fighter, 5)) {
            float parameters[] = {0, 0, 11};
            BeamPart(fighter, 869, 100, 105, parameters);
            fighter.PlayCharacterSound(10);
            ++fighter.action_data[1];
        }
    }
}

} // namespace marisa_update
