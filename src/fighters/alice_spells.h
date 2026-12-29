#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/alice.h"
#include "fighters/spell_update.h"

namespace alice_update {

using namespace action_update;

__forceinline void SpellBackground(Alice& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(3, 2);
}

__forceinline bool AdvanceSpell(Alice& fighter) {
    SpellBackground(fighter);
    if (fighter.sequence == 1 && fighter.sequence_time >= 39) {
        fighter.NextSequence();
        return false;
    }
    AdvanceOrIdle(fighter);
    return true;
}

__forceinline void SingleDollSpell(Alice& fighter, short object, int sound) {
    if (!AdvanceSpell(fighter)) {
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        CastSpell(fighter, -34, 114);
    }
    if (fighter.sequence == 2 && fighter.frame == 2 && !fighter.frame_time) {
        fighter.PlayCharacterSound(sound);
        float parameters[] = {0, 0, 0};
        fighter.Spawn(object, fighter.position.x + 125 * fighter.direction,
                      fighter.position.y + 120, fighter.direction, 1, parameters, 3);
    }
}

__forceinline void RingSpell(Alice& fighter, bool double_ring) {
    if (!AdvanceSpell(fighter)) {
        return;
    }
    if (EnteredFrame(fighter, 2)) {
        CastSpell(fighter, -44, 100);
    }
    if (EnteredFrame(fighter, 6)) {
        fighter.PlayCharacterSound(double_ring ? 26 : 22);
        for (int angle = 0; angle < (double_ring ? 720 : 360); angle += 60) {
            float parameters[] = {0, 0, 0, static_cast<float>(angle)};
            fighter.Spawn(double_ring ? 854 : 851,
                          fighter.position.x + (double_ring ? 0 : 32 * fighter.direction),
                          fighter.position.y + 104, fighter.direction, -1, parameters, 4);
        }
    }
}

__forceinline void OverheadSpell(Alice& fighter, bool airborne, bool multiple) {
    fighter.SetSpellBackground(3, 2);
    CommandTimers(fighter, multiple ? 80 : 60, 18);
    if (airborne && EnteredSequence(fighter, 4)) {
        fighter.gravity.y = 0.5f;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, airborne ? 5 : 3)) {
            CastSpell(fighter, -60, 147);
        }
        if (EnteredFrame(fighter, airborne ? 6 : 4)) {
            if (multiple) {
                for (int i = 0; i < 6; ++i) {
                    float parameters[] = {0, 0, 0, static_cast<float>(i)};
                    fighter.Spawn(855, fighter.position.x - 50 * fighter.direction,
                                  fighter.position.y + 184, fighter.direction, -1, parameters, 4);
                }
            } else {
                float parameters[] = {0, 0, 0};
                fighter.Spawn(852, fighter.position.x - 50 * fighter.direction,
                              fighter.position.y + 184, fighter.direction, -1, parameters, 3);
            }
        }
    }
}

// Each side has a separate counter. Both are sampled on even sequence ticks.
__forceinline void SymmetricDolls(Alice& fighter, int side) {
    short& count = fighter.action_data[side];
    if (fighter.sequence_time % 2 == 0 && count <= 7) {
        fighter.PlayCharacterSound(28);
        float parameters[] = {count % 4 * 6 - 60.0f, count * 3.0f + 20, 0,
                              static_cast<float>(count)};
        fighter.Spawn(856, fighter.position.x, fighter.position.y + 110,
                      side == 0 ? fighter.direction : -fighter.direction, -1, parameters, 4);
        ++count;
    }
}

__forceinline void MirroredSpell(Alice& fighter) {
    SpellBackground(fighter);
    if (fighter.sequence == 1) {
        SymmetricDolls(fighter, 0);
        SymmetricDolls(fighter, 1);
        if (fighter.sequence_time >= 90) {
            fighter.NextSequence();
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(28);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 2)) {
        CastSpell(fighter, 20, 131);
    }
}

__forceinline void AngledDoll(Alice& fighter, float angle) {
    fighter.PlayCharacterSound(5);
    float parameters[] = {-30, 30, 0, angle};
    fighter.Spawn(857, fighter.position.x + 20 * fighter.direction, fighter.position.y + 110,
                  fighter.direction, 1, parameters, 4);
}

__forceinline void AirAngledSpell(Alice& fighter) {
    if (fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    if (fighter.sequence <= 1) {
        fighter.SetSpellBackground(3, 2);
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 40) {
        fighter.NextSequence();
        fighter.gravity.y = 0.5f;
        return;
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
        CastSpell(fighter, -63, 150);
    }
    if (EnteredSequence(fighter, 1)) {
        AngledDoll(fighter, 0);
    }
}

__forceinline void TimedSpell(Alice& fighter, bool airborne) {
    if (fighter.sequence <= 2) {
        fighter.SetSpellBackground(3, 2);
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 2)) {
        CastSpell(fighter, airborne ? 8 : 13, airborne ? 136 : 110);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(35);
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= 24) {
        fighter.NextSequence();
        if (airborne) {
            fighter.gravity.y = 0.5f;
        }
    }
}

// Even the fixed first spawn consumes both offset draws before selecting
// its layer. This also happens on sequence changes in the aerial version.
__forceinline void AirSpellDoll(Alice& fighter) {
    float parameters[3];
    parameters[0] = RandomU32() % 110 - 60.0f;
    parameters[1] = RandomU32() % 170 + 10.0f;
    if (!fighter.sequence_time) {
        parameters[0] = 20;
        parameters[1] = 100;
    }
    parameters[2] = 0;
    if (RandomRange(100) <= 50) {
        fighter.action_data[1] = 1;
    } else {
        fighter.action_data[1] = -1;
    }
    const float x = fighter.position.x + parameters[0] * fighter.direction;
    const float y = fighter.position.y + parameters[1];
    fighter.Spawn(860, x, y, fighter.direction, fighter.action_data[1], parameters, 3);
    ++fighter.action_data[0];
}

__forceinline void AirMarchSpell(Alice& fighter) {
    if (fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    fighter.SetSpellBackground(3, 2);
    if ((fighter.sequence == 1 || fighter.sequence == 2) && fighter.sequence_time % 5 == 0) {
        AirSpellDoll(fighter);
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= 100) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence <= 2 && !fighter.time_stop) {
        fighter.speed.y -= 0.05f;
    }
    if (fighter.sequence == 3) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.NextSequence();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 2)) {
            fighter.action_values[0] = fighter.speed.x;
            fighter.action_values[1] = fighter.speed.y;
            fighter.speed.x = 0;
            fighter.speed.y = 0;
            CastSpell(fighter, 8, 136);
        }
        if (EnteredFrame(fighter, 3)) {
            fighter.speed.x = fighter.action_values[0];
            fighter.speed.y = fighter.action_values[1];
        }
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kFalling);
    }
}

} // namespace alice_update
