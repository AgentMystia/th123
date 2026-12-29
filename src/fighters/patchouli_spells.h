#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/patchouli.h"
#include "fighters/spell_update.h"

namespace patchouli_update {

using namespace action_update;

__forceinline void TripleShot(Patchouli& fighter, int x, int y) {
    float shot[3];
    shot[0] = Sin(static_cast<float>(fighter.action_data[0] * 10)) * fighter.action_values[0];
    shot[1] = 25;
    shot[2] = 1;
    fighter.Spawn(851, fighter.position.x + x * fighter.direction,
                  fighter.position.y + y, fighter.direction, 1, shot, 3);
    shot[0] = Sin(static_cast<float>(fighter.action_data[0] * 10)) * -fighter.action_values[0];
    shot[1] = 25;
    shot[2] = 1;
    fighter.Spawn(851, fighter.position.x + x * fighter.direction,
                  fighter.position.y + y, fighter.direction, 1, shot, 3);
    shot[2] = 2;
    fighter.Spawn(851, fighter.position.x + x * fighter.direction,
                  fighter.position.y + y, fighter.direction, 1, shot, 3);
    fighter.PlayCharacterSound(2);
}

__forceinline void DoubleShot(Patchouli& fighter, bool air) {
    float shot[3];
    shot[0] = air ? RandomRange(50) * 0.1f - 80 : -80;
    shot[1] = 25;
    shot[2] = 0;
    fighter.Spawn(861, fighter.position.x + 63 * fighter.direction, fighter.position.y + 117,
                  fighter.direction, 1, shot, 3);
    shot[0] = air ? RandomRange(50) * 0.1f + 80 : 80;
    shot[1] = 25;
    shot[2] = 1;
    fighter.Spawn(861, fighter.position.x + 63 * fighter.direction, fighter.position.y + 117,
                  fighter.direction, 1, shot, 3);
    fighter.PlayCharacterSound(64);
}

__forceinline void StreamSpell(Patchouli& fighter, bool air, bool triple) {
    if (!air) {
        fighter.CheckLedge();
    }
    fighter.SetSpellBackground(5, 2);
    if (air) {
        if (fighter.sequence == 3) {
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
    }
    if (fighter.action_data[0] > 0) {
        ++fighter.action_data[0];
        fighter.action_values[0] += 0.5f;
        if (fighter.action_data[0] % (triple ? 2 : 8) == 1 &&
            fighter.action_data[1] < (triple ? 20 : 6)) {
            if (triple) {
                TripleShot(fighter, air ? 71 : 63, air ? 115 : 117);
            } else {
                DoubleShot(fighter, air);
            }
            ++fighter.action_data[1];
        }
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 60) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.sequence_time = 0;
    }
    if (air && EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kFalling);
        return;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 3)) {
            CastWithTimeStop(fighter, air ? 41 : 33, air ? 192 : 188);
        }
        if (EnteredFrame(fighter, 4)) {
            fighter.action_data[0] = 1;
        }
    }
    if (air && fighter.sequence == 2 && EnteredFrame(fighter, 2)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void OuterOrb(Patchouli& fighter, float* shot, float angle) {
    shot[0] = angle;
    shot[1] = 0;
    shot[2] = 1;
    fighter.Spawn(852, fighter.position.x + Cos(-shot[0]) * 150 * fighter.direction,
                  fighter.position.y + 100 + Sin(shot[0]) * 150, fighter.direction, 1, shot, 3);
}

__forceinline void OrbFlight(Patchouli& fighter) {
    fighter.SetSpellBackground(5, 2);
    if (!fighter.sequence || fighter.sequence == 2) {
        fighter.CheckLedge();
    }
    if (EnteredSequence(fighter, 0)) {
        CastWithTimeStop(fighter, 30, 95);
    }
    if (fighter.sequence == 1) {
        if (fighter.collision != AttackObject::kNoContact && ++fighter.action_data[0] >= 8) {
            fighter.collision = AttackObject::kNoContact;
            fighter.action_data[0] = 0;
        }
        if (!fighter.frame && !fighter.frame_time) {
            fighter.PlayCharacterSound(52);
        }
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.sequence_time >= 180) {
            fighter.SetAction(Character::kFalling);
            fighter.gravity.y = 0.5f;
            return;
        }
        if (fighter.sequence_time % 5 == 0) {
            float shot[] = {0, 0, 3};
            fighter.Spawn(852, fighter.position.x, fighter.position.y + 100, fighter.direction,
                          1, shot, 3);
        }
        if (fighter.IsLanding()) {
            fighter.NextSequence();
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.sequence_time = 0;
        fighter.speed.x = 2;
        fighter.speed.y = 3.5f;
        fighter.gravity.y = 0.05f;
        float shot[] = {0, 0, 0};
        fighter.Spawn(852, fighter.position.x, fighter.position.y + 100, fighter.direction,
                      -1, shot, 3);
        OuterOrb(fighter, shot, 30);
        OuterOrb(fighter, shot, -90);
        OuterOrb(fighter, shot, 150);
        for (float i = 0; i < 4; ++i) {
            shot[0] = i * 90 + 45;
            shot[1] = 100;
            shot[2] = 2;
            fighter.Spawn(852, fighter.position.x + Cos(-shot[0]) * 100 * fighter.direction,
                          fighter.position.y + 100 + Sin(shot[0]) * 100, fighter.direction,
                          1, shot, 3);
        }
    }
}

__forceinline void SpawnElement(Patchouli& fighter, float* shot) {
    fighter.Spawn(855, fighter.position.x, fighter.position.y + 100, fighter.direction, 1, shot, 3);
}

__forceinline void ReleaseElements(Patchouli& fighter) {
    fighter.spell_605_time = 1200;
    fighter.PlayCharacterSound(60);
    float shot[3];
    for (float i = 0; i < 5; ++i) {
        shot[0] = i * 72;
        shot[1] = 0;
        shot[2] = i;
        SpawnElement(fighter, shot);
    }
    for (float i = 0; i < 5; ++i) {
        shot[0] = i * 72;
        shot[1] = 25;
        shot[2] = i + 20;
        SpawnElement(fighter, shot);
    }
    for (int i = 0; i < 30; ++i) {
        shot[0] = RandomRange(360);
        shot[1] = RandomRange(15) + 15.0f;
        shot[2] = static_cast<int>(i % 5u) + 5.0f;
        SpawnElement(fighter, shot);
    }
    fighter.NextSequence();
}

__forceinline void FiveElements(Patchouli& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(5, 2);
    if (fighter.sequence == 1 && fighter.sequence_time % 10 == 0) {
        if (fighter.action_values[0] >= 10) {
            ReleaseElements(fighter);
            return;
        }
        float shot[3];
        for (int i = 0; i < 12; ++i) {
            shot[0] = RandomRange(360);
            shot[1] = RandomRange(15) + 5.0f;
            shot[2] = fighter.action_values[0];
            SpawnElement(fighter, shot);
        }
        fighter.PlayCharacterSound(59);
        shot[0] = 0;
        shot[1] = 0.5f;
        shot[2] = fighter.action_values[0] + 5;
        SpawnElement(fighter, shot);
        ++fighter.action_values[0];
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 4)) {
        fighter.action_values[0] = 5;
        CastWithTimeStop(fighter, -51, 75);
    }
}

} // namespace patchouli_update
