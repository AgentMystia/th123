#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/patchouli.h"
#include "fighters/patchouli_update.h"
#include "fighters/story_motion.h"

namespace patchouli_update {

using namespace action_update;

// The two story cards gather particles around the frame's anchor until
// thirty ticks before the attack, then turn to face the opponent.
__forceinline void Gather(Patchouli& fighter, float kind) {
    float particle[] = {RandomRange(360), RandomRange(400) + 200.0f, kind};
    fighter.Spawn(970, fighter.position.x +
                      (Cos(-particle[0]) * particle[1] + fighter.attack_frame->effect_x) *
                          fighter.direction,
                  fighter.position.y - fighter.attack_frame->effect_y +
                      Sin(-particle[0]) * particle[1],
                  fighter.direction, 1, particle, 3);
}

__forceinline bool GatherStoryCard(Patchouli& fighter, float kind) {
    if (!fighter.sequence && fighter.sequence_time % 2 == 0) {
        Gather(fighter, kind);
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 2 == 0 &&
            fighter.sequence_time <= fighter.action_data[0] - 30) {
            Gather(fighter, kind);
        }
        if (fighter.sequence_time >= fighter.action_data[0]) {
            fighter.NextSequence();
            fighter.TurnKeepingSpeed();
            return true;
        }
    }
    return false;
}

__forceinline void StoryOrbits(Patchouli& fighter) {
    fighter.CheckLedge();
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 180;
            fighter.action_data[1] = 120;
            fighter.action_values[0] = 20;
            break;
        case 2:
            fighter.action_data[0] = 180;
            fighter.action_data[1] = 120;
            fighter.action_values[0] = 16;
            break;
        case 1:
            fighter.action_data[0] = 120;
            fighter.action_data[1] = 150;
            fighter.action_values[0] = 12;
            break;
        case 0:
            fighter.action_data[0] = 120;
            fighter.action_data[1] = 180;
            fighter.action_values[0] = 8;
            break;
        }
    }
    if (GatherStoryCard(fighter, 0)) {
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(11);
        float shot[] = {0, 0, 3, fighter.action_values[0]};
        fighter.Spawn(900, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                      fighter.position.y - fighter.attack_frame->effect_y,
                      fighter.direction, 1, shot, 4);
    }
    if (fighter.sequence == 3 && fighter.sequence_time >= fighter.action_data[1]) {
        fighter.NextSequence();
    }
}

__forceinline void StoryDrift(Patchouli& fighter) {
    if (fighter.direction == 1) {
        if (fighter.position.x > 640) {
            fighter.speed.x -= 0.05f;
        } else {
            fighter.speed.x += 0.05f;
        }
    } else {
        if (fighter.position.x < 640) {
            fighter.speed.x -= 0.025f;
        } else {
            fighter.speed.x += 0.025f;
        }
    }
    if (fighter.speed.x > 6) {
        fighter.speed.x = 6;
    }
    if (fighter.speed.x < -6) {
        fighter.speed.x = -6;
    }
    if (fighter.position.y < 175) {
        fighter.speed.y += 0.02f;
    } else {
        fighter.speed.y -= 0.02f;
    }
    if (fighter.speed.y > 4.5f) {
        fighter.speed.y = 4.5f;
    }
    if (fighter.speed.y < -4.5f) {
        fighter.speed.y = -4.5f;
    }
}

__forceinline void StorySpiral(Patchouli& fighter) {
    if (fighter.sequence <= 2 || fighter.sequence == 6) {
        fighter.CheckLedge();
    } else if (fighter.sequence > 3) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(6);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    if (GatherStoryCard(fighter, 1)) {
        return;
    }
    if (fighter.sequence == 3) {
        if (fighter.sequence_time % fighter.action_data[2] == 0 && fighter.action_values[0] > 0) {
            fighter.PlayCharacterSound(5);
            fighter.TrackOpponent(180, -180);
            float shot[] = {fighter.aim_angle, 150, 3, fighter.action_values[1]};
            if (static_cast<int>(fighter.action_values[0]) % 2 == 0) {
                shot[3] = -fighter.action_values[1];
            }
            fighter.Spawn(910, fighter.position.x + Cos(-shot[0]) * shot[1] * fighter.direction,
                          fighter.position.y + 100 + Sin(-shot[0]) * shot[1],
                          fighter.direction, 1, shot, 4);
            --fighter.action_values[0];
        }
        StoryDrift(fighter);
        if (fighter.sequence_time > fighter.action_data[1]) {
            fighter.NextSequence();
            fighter.gravity.y = 0.15f;
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 120;
            fighter.action_data[1] = 480;
            fighter.action_data[2] = 40;
            fighter.action_values[0] = 7;
            fighter.action_values[1] = 540;
            break;
        case 2:
            fighter.action_data[0] = 120;
            fighter.action_data[1] = 420;
            fighter.action_data[2] = 60;
            fighter.action_values[0] = 5;
            fighter.action_values[1] = 540;
            break;
        case 1:
            fighter.action_data[0] = 120;
            fighter.action_data[1] = 360;
            fighter.action_data[2] = 60;
            fighter.action_values[0] = 5;
            fighter.action_values[1] = 180;
            break;
        case 0:
            fighter.action_data[0] = 120;
            fighter.action_data[1] = 300;
            fighter.action_data[2] = 60;
            fighter.action_values[0] = 3;
            fighter.action_values[1] = 180;
            break;
        }
    }
}

__forceinline void Reposition(Patchouli& fighter) {
    if (fighter.sequence <= 1) {
        if (EnteredSequence(fighter, 0)) {
            if (fighter.position.x < 640) {
                fighter.action_values[4] = 700.0f + RandomRange(360);
            } else {
                fighter.action_values[4] = 580.0f - RandomRange(360);
            }
            fighter.action_values[3] = RandomRange(260) + 60.0f;
            if (fighter.position.x > fighter.action_values[4]) {
                fighter.direction = -1;
            } else {
                fighter.direction = 1;
            }
        }
        fighter.speed.x = (fighter.action_values[4] - fighter.position.x) * 0.02f
            * fighter.direction;
        fighter.speed.y = (fighter.action_values[3] - fighter.position.y) * 0.02f;
        if (fighter.speed.x > 6) {
            fighter.speed.x = 6;
        }
        if (fighter.speed.y > 6) {
            fighter.speed.y = 6;
        }
        if (Square(fighter.action_values[4] - fighter.position.x) +
            Square(fighter.action_values[3] - fighter.position.y) <= 900) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2) {
        fighter.speed.x *= 0.98f;
        fighter.speed.y *= 0.98f;
    }
    if (fighter.Advance()) {
        fighter.SetAction(720);
        fighter.SetSequence(3);
    }
}

__forceinline void StoryEntrance(Patchouli& fighter, bool right) {
    if (!fighter.sequence) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.position.y <= 150) {
            fighter.PlayCharacterSound(6);
            fighter.SetSequence(1);
            fighter.Stop();
            fighter.gravity.y = 0.2f;
            fighter.speed.y = 4;
            float particle[3];
            particle[2] = 0;
            particle[1] = 12;
            for (int angle = 0; angle < 360; angle += 45) {
                particle[0] = RandomRange(30) + angle;
                SetRingLayer(fighter, particle[0]);
                fighter.Spawn(820, fighter.position.x + Cos(-particle[0]) * 75,
                              fighter.GroundHeight() + Sin(-particle[0]) * 75 * 0.25f,
                              fighter.direction, fighter.action_data[0], particle, 3);
            }
            return;
        }
    }
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            if (right) {
                fighter.PlayCommonSound(30);
            }
            fighter.SetSequence(3);
            fighter.position.x = right ? 800 : 480;
            fighter.position.y = fighter.GroundHeight();
            if (!right) {
                fighter.PlayCommonSound(30);
            }
            fighter.Stop();
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(right ? Character::kStoryIdle : Character::kIdle);
    }
}

} // namespace patchouli_update
