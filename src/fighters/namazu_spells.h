#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/butterfly_spells.h"
#include "fighters/namazu.h"
#include "fighters/spell_update.h"

namespace namazu_update {

using namespace action_update;
using namespace butterfly_update;

__forceinline void SideSpell(Namazu& fighter, bool air) {
    if (!air || fighter.sequence == 4) {
        fighter.CheckLedge();
    }
    if (!air || fighter.sequence <= 2) {
        fighter.SetSpellBackground(2, 2);
    }
    if (air && (fighter.sequence == 2 || fighter.sequence == 3) &&
        LandSpell(fighter, 4, true)) {
        return;
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 48) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        float args[3] = { 0, 0, 4 };
        fighter.Spawn(851, fighter.position.x + fighter.direction * 105,
                      fighter.position.y + 146, fighter.direction, 1, args, 3);
        fighter.PlayCharacterSound(51);
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 2)) {
            if (air) {
                fighter.action_values[0] = fighter.speed.x;
                fighter.action_values[1] = fighter.speed.y;
                fighter.Stop();
            }
            CastWithTimeStop(fighter, -40, 150);
        }
        if (air && EnteredFrame(fighter, 3)) {
            fighter.speed.x = fighter.action_values[0];
            fighter.speed.y = fighter.action_values[1];
        }
    }
    if (air && fighter.sequence == 2 && EnteredFrame(fighter, 1)) {
        fighter.gravity.y = 0.2f;
    }
}

__forceinline void ForwardSpell(Namazu& fighter, short id) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(2, 2);
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 7)) {
        float args[3] = { 0, 25, 0 };
        fighter.Spawn(id, fighter.position.x + fighter.direction * 85,
                      fighter.position.y + 140, fighter.direction, 1, args, 3);
        fighter.PlayCharacterSound(52);
    }
    if (EnteredFrame(fighter, 2)) {
        CastWithTimeStop(fighter, -80, 145);
    }
}

__forceinline void CircleSpell(Namazu& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(2, 2);
    if (fighter.sequence == 2 && fighter.sequence_time >= 48) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 2)) {
        fighter.sequence_time = 0;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 2)) {
            CastWithTimeStop(fighter, 0, 125);
        }
        if (EnteredFrame(fighter, 4)) {
            for (float i = 0; i < 12; ++i) {
                float args[3] = { i * 30, 4, 12 };
                fighter.Spawn(856, fighter.position.x + Cos(-args[0]) * 100 * fighter.direction,
                              fighter.position.y + Sin(-args[0]) * 100 + 100,
                              fighter.direction, 1, args, 3);
            }
            fighter.PlayCharacterSound(10);
        }
    }
}

// The ground and air versions share both random draws across the two sides.
__forceinline void SpawnPair(Namazu& fighter, bool air) {
    const float offset = RandomRange(125) + 50.0f;
    const float height = fighter.action_data[0] * 60.0f + 100;
    float args[3];
    args[0] = 5.0f - RandomRange(10);
    args[1] = 35;
    args[2] = 12;
    if (air) {
        fighter.Spawn(857, fighter.position.x + fighter.direction * offset,
                      fighter.position.y + height, fighter.direction, -1, args, 3);
        fighter.Spawn(857, fighter.position.x - fighter.direction * offset,
                      fighter.position.y + height, fighter.direction, 1, args, 3);
    } else {
        fighter.Spawn(857, fighter.position.x + fighter.direction * offset,
                      height, fighter.direction, -1, args, 3);
        fighter.Spawn(857, fighter.position.x - fighter.direction * offset,
                      height, fighter.direction, 1, args, 3);
    }
    fighter.PlayCharacterSound(16);
    ++fighter.action_data[0];
}

__forceinline void PairedSpell(Namazu& fighter, bool air) {
    if (!air || fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    if (!air || fighter.sequence <= 2) {
        fighter.SetSpellBackground(2, 2);
    }
    if (air && (fighter.sequence == 3 || fighter.sequence == 4) &&
        LandSpell(fighter, 5, false)) {
        return;
    }
    if (fighter.sequence == 1) {
        if (!(fighter.sequence_time % 15) && fighter.action_data[0] <= 3) {
            SpawnPair(fighter, air);
        }
        if (fighter.sequence_time >= 60) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= 0) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 2)) {
        fighter.sequence_time = 0;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 3)) {
        CastWithTimeStop(fighter, -40, 153);
        float args[3] = { 0, 0, 14 };
        fighter.Spawn(857, fighter.position.x - fighter.direction * 20,
                      fighter.position.y, fighter.direction, -1, args, 3);
    }
    if (air && fighter.sequence == 3 && EnteredFrame(fighter, 2)) {
        fighter.gravity.y = 0.25f;
    }
}

} // namespace namazu_update
