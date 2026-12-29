#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/yuyuko.h"
#include "fighters/action_update.h"
#include "fighters/butterfly_spells.h"
#include "fighters/spell_update.h"

#include <cassert>

namespace yuyuko_update {

using namespace action_update;
using namespace butterfly_update;

__forceinline void SideSpell(Yuyuko& fighter, bool air) {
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
    if (fighter.sequence == 1 && fighter.sequence_time >= (air ? 63 : 48)) {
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
            CastSpell(fighter, -40, 150);
        }
        if (air && EnteredFrame(fighter, 3)) {
            fighter.speed.x = fighter.action_values[0];
            fighter.speed.y = fighter.action_values[1];
        }
    }
    if (air && fighter.sequence == 2 && EnteredFrame(fighter, 1)) {
        fighter.gravity.y = 0.2f;
    }
    if (air && EnteredSequence(fighter, 3)) {
        fighter.SetAction(Character::kFalling);
    }
}

__forceinline void ForwardSpell(Yuyuko& fighter, short id) {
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
        CastSpell(fighter, -80, 145);
    }
}

__forceinline void CircleSpell(Yuyuko& fighter, bool air) {
    if (!air) {
        fighter.CheckLedge();
    }
    if (!air || fighter.sequence <= 3) {
        fighter.SetSpellBackground(2, 2);
    }
    if (air && fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= (air ? 40 : 48)) {
        if (air) {
            fighter.gravity.y = 0.5f;
        }
        fighter.NextSequence();
        return;
    }
    if (air && (fighter.sequence == 3 || fighter.sequence == 4) &&
        LandSpell(fighter, 5, true)) {
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 2)) {
        fighter.sequence_time = 0;
    }
    if (!fighter.sequence) {
        if (EnteredFrame(fighter, 2)) {
            CastSpell(fighter, 0, 125);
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

__forceinline void SpawnPair(Yuyuko& fighter, bool air) {
    float height, offset;
    // Both 607 and 657 start the counter at zero and only increment it here.
#ifndef TH123_MATCH_RETAIL_LAYOUT
    if (fighter.action_data[0] < 0 || fighter.action_data[0] > 3) {
        return;
    }
#endif
    assert(fighter.action_data[0] >= 0 && fighter.action_data[0] <= 3);
    float args[3];
    switch (fighter.action_data[0]) {
    case 0:
        offset = 125;
        height = 100;
        args[0] = 9;
        break;
    case 1:
        offset = 150;
        height = 160;
        args[0] = 3;
        break;
    case 2:
        offset = 170;
        height = 220;
        args[0] = -3;
        break;
    case 3:
        offset = 180;
        height = 280;
        args[0] = -9;
        break;
    }
    args[0] = args[0] - RandomRange(30) * 0.1f;
    args[1] = 35;
    args[2] = 12;
    if (air) {
        fighter.Spawn(857, fighter.position.x + offset * fighter.direction,
                      fighter.position.y + height, fighter.direction, -1, args, 3);
        fighter.Spawn(857, fighter.position.x - offset * fighter.direction,
                      fighter.position.y + height, fighter.direction, 1, args, 3);
    } else {
        fighter.Spawn(857, fighter.position.x + offset * fighter.direction,
                      height, fighter.direction, -1, args, 3);
        fighter.Spawn(857, fighter.position.x - offset * fighter.direction,
                      height, fighter.direction, 1, args, 3);
    }
    fighter.PlayCharacterSound(16);
    ++fighter.action_data[0];
}

__forceinline void PairedSpell(Yuyuko& fighter, bool air) {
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
        CastSpell(fighter, -40, 153);
        float args[3] = { 0, 0, 14 };
        fighter.Spawn(857, fighter.position.x - fighter.direction * 20,
                      fighter.position.y, fighter.direction, -1, args, 3);
    }
    if (air && fighter.sequence == 3 && EnteredFrame(fighter, 2)) {
        fighter.gravity.y = 0.25f;
    }
}

// The comparison is inside Sin in each 869 spawn. The integer-angle
// overload therefore receives zero or one degree before truncation.
__forceinline void OrbitBand(Yuyuko& fighter, bool outer, float* args) {
    for (float i = 0; i < fighter.action_values[1]; ++i) {
        args[0] = i * (360 / fighter.action_values[1]) + fighter.action_values[0];
        args[1] = static_cast<float>(fighter.action_data[outer ? 2 : 1]);
        args[2] = outer ? 4.0f : 2.0f;
        args[3] = fighter.state[Yuyuko::kOrbitLevel] * 5.0f + 20;
        if (outer) {
            fighter.Spawn(869,
                          fighter.position.x - Cos(-args[0] - fighter.action_values[2]) * args[1] *
                          fighter.direction,
                fighter.position.y + Sin(-args[0] - fighter.action_values[2]) * args[1] * 0.15f,
                          -fighter.direction, 1 - 2 * static_cast<int>(Sin(-args[0] > 0)), args, 4);
        } else {
            fighter.Spawn(869,
                          fighter.position.x + Cos(-args[0] - fighter.action_values[0]) * args[1] *
                          fighter.direction,
                fighter.position.y + Sin(-args[0] - fighter.action_values[0]) * args[1] * 0.15f,
                          fighter.direction, 1 - 2 * static_cast<int>(Sin(-args[0] > 0)), args, 4);
        }
    }
}

__forceinline void SetOrbit(Yuyuko& fighter, short inner, short outer, float count, float phase) {
    fighter.action_values[0] = 0;
    fighter.action_data[1] = inner;
    fighter.action_values[1] = count;
    fighter.action_data[2] = outer;
    fighter.action_values[2] = phase;
    fighter.action_data[4] = 0;
    fighter.action_values[4] = count + 2;
}

__forceinline void StartOrbit(Yuyuko& fighter) {
    fighter.render_mode = kGrayscale;
    fighter.action_values[3] = 5;
    fighter.action_data[3] = 0;
    switch (fighter.state[Yuyuko::kOrbitLevel]) {
    case 1:
        SetOrbit(fighter, 100, 150, 6, 0);
        break;
    case 2:
        SetOrbit(fighter, 150, 200, 8, 8);
        break;
    case 3:
        SetOrbit(fighter, 175, 225, 10, 10);
        break;
    case 4:
        SetOrbit(fighter, 200, 250, 12, 12);
        break;
    }
    float args[4];
    OrbitBand(fighter, false, args);
    OrbitBand(fighter, true, args);
    fighter.PlayCharacterSound(21);
}

__forceinline void OrbitBurst(Yuyuko& fighter, bool reverse, float angle, float* args) {
    if (reverse) {
        fighter.Spawn(869,
                      fighter.position.x - Cos(-angle - fighter.action_values[0]) *
                      (fighter.action_data[1] * 0.75f) * fighter.direction,
                      fighter.position.y + Sin(-angle - fighter.action_values[0]) *
                      (fighter.action_data[1] * 0.75f) * 0.15f,
                      -fighter.direction, 1 - 2 * static_cast<int>(Sin(-args[0] > 0)), args, 3);
    } else {
        fighter.Spawn(869,
                      fighter.position.x + Cos(-angle - fighter.action_values[0]) *
                      (fighter.action_data[1] * 0.75f) * fighter.direction,
                      fighter.position.y + Sin(-angle - fighter.action_values[0]) *
                      (fighter.action_data[1] * 0.75f) * 0.15f,
                      fighter.direction, 1 - 2 * static_cast<int>(Sin(-args[0] > 0)), args, 3);
    }
}

__forceinline void ReleaseOrbit(Yuyuko& fighter, bool reverse, float* args, float& angle) {
    // Frame 2 raises the level before the burst phase. The final burst
    // reuses the last pair of values written by the level loop below.
#ifndef TH123_MATCH_RETAIL_LAYOUT
    if (fighter.state[Yuyuko::kOrbitLevel] < 1 || fighter.state[Yuyuko::kOrbitLevel] > 4) {
        return;
    }
#endif
    assert(fighter.state[Yuyuko::kOrbitLevel] >= 1 && fighter.state[Yuyuko::kOrbitLevel] <= 4);
    float i = 0;
    if (!(0.0f < fighter.action_values[4])) {
        return;
    }
    do {
        angle = i * (360 / fighter.action_values[4]);
        for (float k = 0; k < fighter.state[Yuyuko::kOrbitLevel]; ++k) {
            if (reverse) {
                args[0] = fighter.action_data[4] * 10.0f -
                    (Cos(-angle) * 25 * fighter.direction + 80) - k * 20;
            } else {
                args[0] = Cos(-angle) * 25 * fighter.direction - 80 +
                    fighter.action_data[4] * 10.0f - k * 20;
            }
            args[1] = 9 - k * 2;
            args[2] = reverse ? 9.0f : 6.0f;
            OrbitBurst(fighter, reverse, angle, args);
        }
        args[2] = 5;
        OrbitBurst(fighter, reverse, angle, args);
        ++i;
    } while (i < fighter.action_values[4]);
}

__forceinline void OrbitSpell(Yuyuko& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(2, 2);
    if (fighter.sequence <= 2 && fighter.sequence >= 1) {
        fighter.action_values[0] += fighter.action_values[3];
        fighter.action_values[3] *= 0.85f;
        if (fighter.action_values[3] < 0.5f) {
            fighter.action_values[3] = 0.5f;
            if (++fighter.action_data[0] >= (4 - fighter.state[Yuyuko::kOrbitLevel]) * 5) {
                fighter.action_data[3] = 1;
            }
        }
    }
    if (fighter.sequence == 2) {
        if (fighter.sequence_time >= 180) {
            fighter.NextSequence();
            fighter.render_mode = kNormal;
            return;
        }
        if (fighter.sequence_time >= 60 && !(fighter.sequence_time % 30) &&
            fighter.action_data[4] < 4) {
            fighter.PlayCharacterSound(11);
            float args[3];
            float angle;
            if (!(fighter.action_data[4] % 2)) {
                ReleaseOrbit(fighter, false, args, angle);
                ++fighter.action_data[4];
            } else {
                ReleaseOrbit(fighter, true, args, angle);
                ++fighter.action_data[4];
            }
        }
        if (fighter.sequence_time % 15 - fighter.state[Yuyuko::kOrbitLevel] * 2 == 0) {
            float args[3];
            args[0] = -60.0f - RandomRange(60);
            args[1] = RandomRange(7) + 15.0f;
            args[2] = 1;
            fighter.Spawn(859, fighter.position.x - 300 + RandomRange(600),
                          fighter.position.y, 1 - 2 * (RandomRange(100) > 50), 1, args, 3);
        }
    }
    if (fighter.sequence == 3 &&
        fighter.sequence_time >= (5 - fighter.state[Yuyuko::kOrbitLevel]) * 10) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        StartOrbit(fighter);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 2)) {
        CastSpell(fighter, 0, 125);
        ++fighter.state[Yuyuko::kOrbitLevel];
        if (fighter.state[Yuyuko::kOrbitLevel] > 4) {
            fighter.state[Yuyuko::kOrbitLevel] = 4;
        }
    }
}

} // namespace yuyuko_update
