#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/remilia.h"
#include "fighters/spell_update.h"

namespace remilia_update {

using namespace action_update;

__forceinline bool FloatAboveStage(Remilia& fighter, float height) {
    if (fighter.sequence == 1 || fighter.sequence == 2 || fighter.sequence == 3) {
        fighter.position.y = fighter.GroundHeight() + height - fighter.action_values[0];
        if (fighter.action_values[0] != 0) {
            fighter.action_values[0] *= 0.95f;
        }
        if (fighter.action_values[0] <= 1) {
            fighter.action_values[0] = 0;
        }
    }
    if (fighter.sequence >= 4 && fighter.sequence <= 5) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.SetSequence(6);
            fighter.position.y = fighter.GroundHeight();
            return true;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.y = 0;
    }
    return false;
}

__forceinline void ThrowSpell(Remilia& fighter, short object, float speed, bool enhanced) {
    if (EnteredSequence(fighter, 0)) {
        CastSpell(fighter, -14, 190);
        fighter.PlayCharacterSound(52);
        float effect[] = {0, 0, 0};
        fighter.Spawn(object, fighter.position.x, fighter.position.y,
                      fighter.direction, 1, effect, 3);
    }
    fighter.CheckLedge();
    fighter.SetSpellBackground(6, 2);
    AdvanceOrIdle(fighter);
    if (EnteredFrame(fighter, 12)) {
        float shot[] = {0, speed, 2};
        fighter.Spawn(object, fighter.position.x + fighter.direction * 100,
                      fighter.position.y + 160, fighter.direction, 1, shot, 3);
        shot[2] = 4;
        fighter.Spawn(object, fighter.position.x + fighter.direction * 100,
                      fighter.position.y + 160, fighter.direction, 1, shot, 3);
        if (enhanced) {
            shot[2] = 5;
            fighter.Spawn(object, fighter.position.x + fighter.direction * 100,
                          fighter.position.y + 160, fighter.direction, 1, shot, 3);
        }
        fighter.PlayCharacterSound(53);
    }
}

__forceinline void RushSpark(Remilia& fighter, short object, int x, int y) {
    float trail[] = {0, 0, static_cast<float>(RandomRange(2))};
    fighter.Spawn(object, fighter.position.x + fighter.direction * x, fighter.position.y + y,
                  fighter.direction, 1, trail, 3);
}

__forceinline void OrbitSpell(Remilia& fighter) {
    fighter.SetSpellBackground(6, 2);
    if (fighter.sequence == 1) {
        if (fighter.sequence_time >= 120) {
            fighter.NextSequence();
            return;
        }
        if (fighter.sequence_time % 15 == 0 && fighter.action_values[0] < 4) {
            const double offset = fighter.action_values[0] * 90.0;
            float familiar[] = {static_cast<float>(offset + fighter.action_values[2]), 0, 1, 0};
            fighter.Spawn(857, fighter.position.x + fighter.direction * 20,
                          fighter.position.y + 100, fighter.direction, 1, familiar, 4);
            if (fighter.action_values[0] == 0) {
                familiar[2] = 0;
                fighter.Spawn(857, fighter.position.x + fighter.direction * 20,
                              fighter.position.y + 100, fighter.direction, 1, familiar, 4);
            }
            fighter.owner->PlayCharacterSound(16);
            ++fighter.action_values[0];
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.action_values[2] = -Atan2(fighter.opponent->position.y - fighter.position.y,
            (fighter.opponent->position.x - fighter.position.x) * fighter.direction);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 3)) {
        CastSpell(fighter, 0, 100);
    }
}

__forceinline void DashSpell(Remilia& fighter) {
    fighter.CheckLedge();
    if (fighter.sequence <= 1) {
        fighter.SetSpellBackground(6, 2);
        if (fighter.sequence == 1 && ++fighter.action_data[0] >= 60) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2) {
        BrakeForward(fighter, 1);
    }
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && EnteredFrame(fighter, 6)) {
        CastAtAnchor(fighter, true);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(64);
        float effect[] = {0, 0, 1};
        fighter.Spawn(859, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, -1, effect, 3);
    }
    if (fighter.sequence == 2) {
        if (EnteredFrame(fighter, 1)) {
            fighter.speed.x = 40;
        }
        if (EnteredFrame(fighter, 2)) {
            fighter.ShakeCamera(3);
            fighter.speed.x = 20;
            float burst[] = {0, 0, 0};
            fighter.Spawn(859, fighter.position.x, fighter.position.y,
                          fighter.direction, 1, burst, 3);
            fighter.PlayCharacterSound(65);
            for (float i = 0; i < 20; ++i) {
                burst[0] = i * 18 + RandomRange(10);
                burst[1] = RandomRange(40) * 0.1f + 18;
                burst[2] = 2;
                fighter.Spawn(859, fighter.position.x, fighter.position.y, fighter.direction,
                              1 - (Sin(-burst[0]) > 0) * 2, burst, 3);
            }
        }
    }
}

} // namespace remilia_update
