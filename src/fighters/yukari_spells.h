#pragma once

#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/spell_update.h"
#include "fighters/yukari.h"
#include "fighters/yukari_shots.h"

namespace yukari_update {

using namespace action_update;

enum ShowerArea { kLocalShower, kFullScreen };

__forceinline void BeginSpell(Yukari& fighter) {
    fighter.CheckLedge();
    fighter.SetSpellBackground(2, 2);
    AdvanceOrIdle(fighter);
}

__forceinline void GroundSpell(Yukari& fighter, int object, int cast_frame, int fire_frame,
                              int flash_x, int flash_y, int x, int y, int sound) {
    BeginSpell(fighter);
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, cast_frame)) {
            CastSpell(fighter, flash_x, flash_y);
        }
        if (EnteredFrame(fighter, fire_frame)) {
            float shot[3];
            shot[0] = 0;
            shot[1] = 0;
            shot[2] = 0;
            fighter.Spawn(object, fighter.position.x + x * fighter.direction,
                          fighter.position.y + y, fighter.direction, 1, shot, 3);
            fighter.PlayCharacterSound(sound);
        }
    }
}

__forceinline void FloorSpell(Yukari& fighter, bool reverse) {
    float shot[3];
    shot[0] = 0;
    shot[1] = 14;
    shot[2] = 0;
    fighter.Spawn(852, fighter.position.x, 0, reverse ? -fighter.direction : fighter.direction, 1,
                  shot, 3);
    fighter.PlayCharacterSound(56);
}

__forceinline void CrossArm(Yukari& fighter, float* shot) {
    fighter.Spawn(855, fighter.position.x + 100 * fighter.direction, fighter.position.y + 115, 1, 1,
                  shot, 3);
}

__forceinline void SpellShower(Yukari& fighter, ShotStance stance, ShowerArea area) {
    if (stance == kGroundShot || fighter.sequence <= 3) {
        fighter.SetSpellBackground(2, 2);
    }
    if (stance == kAirShot) {
        if (fighter.sequence == 5) {
            fighter.CheckLedge();
        }
        if (fighter.sequence == 3 || fighter.sequence == 4) {
            fighter.speed.y -= fighter.gravity.y;
            if (fighter.IsLanding()) {
                fighter.SetSequence(5);
                fighter.position.y = fighter.GroundHeight();
                fighter.Stop();
                return;
            }
        }
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 40) {
        fighter.NextSequence();
        return;
    }
    if (fighter.action_data[0] > 0) {
        if (fighter.action_data[0] % (area == kFullScreen ? 5 : 2) == 0 &&
            fighter.action_data[0] <= 60) {
            fighter.PlayCharacterSound(21);
            float shot[3];
            shot[0] = 0;
            shot[1] = fighter.action_values[0];
            shot[2] = 0;
            if (area == kFullScreen) {
                fighter.Spawn(858, RandomRange(1080) + 100.0f, RandomRange(480) + 100.0f,
                              fighter.direction, -1, shot, 3);
            } else {
                fighter.Spawn(856,
                              fighter.position.x + fighter.direction * (100.0f - RandomRange(300)),
                              fighter.position.y + 350 - RandomRange(400), fighter.direction, -1,
                              shot, 3);
            }
            ++fighter.action_values[0];
        }
        ++fighter.action_data[0];
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= (area == kFullScreen ? 20 : 80)) {
        fighter.NextSequence();
        return;
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (fighter.sequence == 0 && EnteredFrame(fighter, 3)) {
        CastSpell(fighter, -114, 172);
        fighter.action_data[0] = 1;
    }
    if (stance == kAirShot && fighter.sequence == 3 && EnteredFrame(fighter, 4)) {
        fighter.gravity.y = 0.25f;
    }
}

// The first gap follows the opponent exactly. The aerial version
// scatters later gaps to the right instead of centering them.
__forceinline void TargetGap(Yukari& fighter, ShotStance stance, int object = 857) {
    fighter.PlayCharacterSound(21);
    float shot[3];
    shot[0] = 0;
    shot[1] = 0;
    shot[2] = 0;
    if (!fighter.action_data[2]) {
        fighter.Spawn(object, fighter.opponent->position.x, fighter.opponent->position.y + 100,
                      fighter.direction, 1, shot, 3);
    } else {
        float x = stance == kAirShot ? fighter.opponent->position.x + RandomRange(640)
                                     : fighter.opponent->position.x + (RandomRange(640) - 320.0f);
        if (x > 1200) {
            x = 1200;
        } else if (x < 80) {
            x = 80;
        }
        float y = RandomRange(480) - 140.0f;
        if (y < -50) {
            y = -50;
        } else if (y > 680) {
            y = 680;
        }
        fighter.Spawn(object, x, y, fighter.direction, 1, shot, 3);
    }
}

__forceinline void TargetSpell(Yukari& fighter, ShotStance stance) {
    if (stance == kGroundShot || fighter.sequence == 1) {
        fighter.CheckLedge();
    } else {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            fighter.SetSequence(1);
            return;
        }
    }
    fighter.SetSpellBackground(2, 2);
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.SetAction(stance == kAirShot ? Character::kFalling : Character::kIdle);
        return;
    }
    if (fighter.action_data[0] == 1) {
        if (fighter.action_data[1] % 5 == 0) {
            if (fighter.action_data[2] < 4) {
                TargetGap(fighter, stance);
            }
            ++fighter.action_data[2];
        }
        ++fighter.action_data[1];
    }
    if (fighter.sequence == 0) {
        if (EnteredFrame(fighter, 4)) {
            CastSpell(fighter, -8, 141);
        }
        if (EnteredFrame(fighter, 5)) {
            fighter.action_data[0] = 1;
        }
        if (stance == kAirShot && EnteredFrame(fighter, 8)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

} // namespace yukari_update
