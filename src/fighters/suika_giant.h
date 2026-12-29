#pragma once

#include "fighters/suika_attacks.h"
#include "fighters/input_actions.h"
#include "fighters/spell_update.h"

namespace suika_update {

using namespace action_update;

// The giant form has a second state machine. Input, physics and timeout
// handling run against the old sequence. Frame effects see the new sequence.

__forceinline void GrowGiant(Suika& fighter) {
    if (fighter.frame >= 6 && fighter.frame <= 15) {
        fighter.center.x = 0;
        fighter.center.y = 0;
        fighter.scale.y = fighter.scale.x = 3 - fighter.action_values[0];
        fighter.action_values[0] *= 0.75f;
    }
}

__forceinline void GiantRing(Suika& fighter, float* args, int x, bool footstep, short id = 855) {
    for (float i = 0; i < (footstep ? 6 : 8); ++i) {
        args[0] = i * (footstep ? 60 : 45) - 20 + RandomRange(40);
        args[1] = footstep ? 20.0f : 30.0f;
        args[2] = 2;
        SelectLayer(fighter, args[0]);
        fighter.Spawn(id, x ? fighter.position.x + x * fighter.direction : fighter.position.x,
                      fighter.position.y, fighter.direction,
                      fighter.action_data[0], args, 3);
    }
}

__forceinline void GiantBurst(Suika& fighter, int x, bool footstep = false, short id = 855) {
    float args[3];
    GiantRing(fighter, args, x, footstep, id);
}

__forceinline void GiantStart(Suika& fighter, short id = 855) {
    float args[3] = { 0, 0, 0 };
    fighter.Spawn(id, fighter.position.x, fighter.position.y, fighter.direction, -1, args, 3);
    GiantRing(fighter, args, 40, false, id);
    fighter.PlayCharacterSound(53);
}

__forceinline void GiantJump(Suika& fighter) {
    fighter.speed.x = 0;
    fighter.speed.y = 0;
    fighter.action_values[0] = 0;
    if (fighter.direction * fighter.input.horizontal > 0) {
        fighter.action_values[0] = 1;
    }
    if (fighter.direction * fighter.input.horizontal < 0) {
        fighter.action_values[0] = -1;
    }
    fighter.SetSequence(3);
}

__forceinline void GiantHit(Suika& fighter) {
    fighter.collision_limit = 1;
    fighter.collision = AttackObject::kNoContact;
}

__forceinline void GiantAttack(Suika& fighter, short sequence) {
    fighter.giant_time -= 45;
    fighter.SetSequence(sequence);
    GiantHit(fighter);
}

__forceinline void GiantTimeout(Suika& fighter) {
    fighter.SetSequence(14);
    fighter.PlayCharacterSound(54);
}

__forceinline void GiantSlam(Suika& fighter, short id = 855) {
    fighter.speed.y -= fighter.gravity.y;
    if (fighter.IsLanding()) {
        fighter.Stop();
        fighter.position.y = fighter.GroundHeight();
        GiantHit(fighter);
        fighter.PlayCharacterSound(58);
        fighter.ShakeCamera(10);
        fighter.SetSequence(13);
        GiantBurst(fighter, 0, false, id);
    }
}

__forceinline void GiantStep(Suika& fighter, short id = 855) {
    fighter.PlayCharacterSound(56);
    fighter.ShakeCamera(2);
    GiantBurst(fighter, 70, true, id);
}

__forceinline void GiantStrike(Suika& fighter, int x, int sound) {
    GiantHit(fighter);
    fighter.PlayCharacterSound(sound);
    fighter.ShakeCamera(10);
    GiantBurst(fighter, x);
}

__forceinline void GiantThrow(Suika& fighter) {
    GiantHit(fighter);
    fighter.PlayCharacterSound(57);
    fighter.ShakeCamera(10);
    float args[4];
    GiantRing(fighter, args, 240, false);
    args[0] = -65;
    args[1] = 20;
    args[2] = 5;
    args[3] = 180;
    fighter.Spawn(855, fighter.position.x + 250 * fighter.direction, fighter.position.y + 460,
                  fighter.direction, 1, args, 4);
}

__forceinline void GiantFrames(Suika& fighter) {
    switch (fighter.sequence) {
    case 0:
        if (fighter.frame >= 6) {
            fighter.giant_time = 480;
        }
        if (EnteredFrame(fighter, 6)) {
            GiantStart(fighter);
        }
        if (EnteredFrame(fighter, 16)) {
            fighter.scale.y = fighter.scale.x = 1;
        }
        break;
    case 1:
        if (EnteredFrame(fighter, 3)) {
            GiantHit(fighter);
        }
        break;
    case 2:
        if (EnteredFrame(fighter, 3)) {
            GiantStep(fighter);
        }
        if (EnteredFrame(fighter, 7)) {
            GiantStep(fighter);
        }
        break;
    case 3:
        if (EnteredFrame(fighter, 4)) {
            fighter.collision = AttackObject::kNoContact;
            fighter.collision_limit = 1;
        }
        break;
    case 7:
        if (EnteredFrame(fighter, 10)) {
            GiantStrike(fighter, 420, 57);
        }
        break;
    case 8:
        if (EnteredFrame(fighter, 6)) {
            GiantStrike(fighter, 310, 58);
        }
        break;
    case 9:
        if (EnteredFrame(fighter, 7)) {
            GiantThrow(fighter);
        }
        break;
    case 10:
        if (EnteredFrame(fighter, 4)) {
            GiantHit(fighter);
            fighter.PlayCharacterSound(57);
        }
        break;
    case 15:
        if (EnteredFrame(fighter, 7)) {
            fighter.PlayCharacterSound(58);
            fighter.ShakeCamera(10);
            float args[3] = { 0, 7, 3 };
            fighter.Spawn(855, fighter.position.x + 210 * fighter.direction, fighter.position.y,
                          fighter.direction, 1, args, 3);
        }
        break;
    case 16:
        if (EnteredFrame(fighter, 3)) {
            GiantHit(fighter);
            fighter.speed.y = 12;
            fighter.gravity.y = 0.3f;
            fighter.speed.x += 4;
            if (fighter.speed.x > 5) {
                fighter.speed.x = 5;
            }
            fighter.PlayCharacterSound(57);
        }
        break;
    }
}

__forceinline void GiantLeap(Suika& fighter) {
    fighter.speed.y = 10;
    fighter.gravity.y = 0.3f;
    fighter.speed.x = fighter.action_values[0] * 5;
    GiantBurst(fighter, 0);
}

__forceinline bool EndGiantAttack(Suika& fighter) {
    if (EnteredSequence(fighter, 7) || EnteredSequence(fighter, 8) ||
        EnteredSequence(fighter, 9)) {
        fighter.SetSequence(1);
        return true;
    }
    if (EnteredSequence(fighter, 10) || EnteredSequence(fighter, 12) ||
        EnteredSequence(fighter, 14)) {
        fighter.SetSequence(1);
        return true;
    }
    return false;
}

} // namespace suika_update
