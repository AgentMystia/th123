#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/iku.h"
#include "fighters/iku_shots.h"

namespace iku_update {

using namespace action_update;

__forceinline void StoryAttack(Iku& fighter) {
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
        fighter.TurnKeepingSpeed();
    }
}

__forceinline void AccelerateTowardOpponent(Iku& fighter, bool returning) {
    ++fighter.action_data[2];
    fighter.action_values[2] = -Atan2(fighter.opponent->position.y - fighter.position.y,
                                    (fighter.opponent->position.x - fighter.position.x) *
                                    fighter.direction);
    fighter.speed.x += Cos(-fighter.action_values[2]) * 0.5f;
    if (returning) {
        if (fighter.speed.x > 5) {
            fighter.speed.x = 5;
        }
        if (fighter.speed.x < -5) {
            fighter.speed.x = -5;
        }
    }
    fighter.speed.y += Sin(-fighter.action_values[2]) * 0.5f;
    if (returning) {
        if (fighter.speed.y > 5) {
            fighter.speed.y = 5;
        }
        if (fighter.speed.y < -5) {
            fighter.speed.y = -5;
        }
    } else if (g_Difficulty == 3) {
        if (fighter.speed.x > 6) {
            fighter.speed.x = 6;
        }
        if (fighter.speed.x < -6) {
            fighter.speed.x = -6;
        }
        if (fighter.speed.y > 6) {
            fighter.speed.y = 6;
        }
        if (fighter.speed.y < -6) {
            fighter.speed.y = -6;
        }
    } else if (g_Difficulty == 0) {
        if (fighter.speed.x > 4) {
            fighter.speed.x = 4;
        }
        if (fighter.speed.x < -4) {
            fighter.speed.x = -4;
        }
        if (fighter.speed.y > 4) {
            fighter.speed.y = 4;
        }
        if (fighter.speed.y < -4) {
            fighter.speed.y = -4;
        }
    } else {
        if (fighter.speed.x > 5) {
            fighter.speed.x = 5;
        }
        if (fighter.speed.x < -5) {
            fighter.speed.x = -5;
        }
        if (fighter.speed.y > 5) {
            fighter.speed.y = 5;
        }
        if (fighter.speed.y < -5) {
            fighter.speed.y = -5;
        }
    }
    fighter.TurnKeepingSpeed();
}

__forceinline void StoryRing(Iku& fighter, float* shot, float offset, float speed) {
    for (float i = 0; i < 12; ++i) {
        shot[0] = offset ? i * 30 + offset : i * 30;
        shot[1] = speed;
        shot[2] = 7;
        fighter.Spawn(920, fighter.position.x, fighter.position.y + 100, fighter.direction, 1, shot,
                      3);
    }
}

__forceinline void StoryWaves(Iku& fighter) {
    fighter.sequence_time = 0;
    float shot[3];
    shot[0] = 0;
    shot[1] = 0;
    shot[2] = 1;
    fighter.Spawn(920, fighter.position.x, fighter.position.y + 100, fighter.direction, -1, shot,
                  3);
    shot[2] = 2;
    fighter.Spawn(920, fighter.position.x, fighter.position.y + 100, fighter.direction, -1, shot,
                  3);
    switch (g_Difficulty) {
    case 3:
        StoryRing(fighter, shot, 0, 6);
        StoryRing(fighter, shot, 10, 4);
        StoryRing(fighter, shot, 20, 2);
        break;
    case 2:
        StoryRing(fighter, shot, 0, 6);
        StoryRing(fighter, shot, 10, 4);
        break;
    case 1:
        StoryRing(fighter, shot, 0, 6);
        break;
    }
    fighter.PlayCharacterSound(13);
}

__forceinline void RevealEntrance(Iku& fighter) {
    if (fighter.action_data[0] == 1) {
        fighter.action_data[0] = 2;
        float cloud[3];
        cloud[0] = 0;
        cloud[1] = 0;
        cloud[2] = 0;
        fighter.Spawn(898, 800, -100, fighter.direction, 1, cloud, 3);
        cloud[2] = 1;
        fighter.Spawn(898, 800, -100, fighter.direction, -1, cloud, 3);
        cloud[2] = 2;
        fighter.Spawn(898, 800, -100, fighter.direction, 1, cloud, 3);
        fighter.PlayCharacterSound(23);
    }
    if (fighter.channels.red < 240) {
        fighter.channels.red += 15;
        fighter.channels.green += 15;
        fighter.channels.blue += 15;
    } else {
        fighter.channels.red = 255;
        fighter.channels.green = 255;
        fighter.channels.blue = 255;
    }
    if (fighter.action_data[0] == 3) {
        fighter.action_values[1] -= 2;
        if (fighter.action_values[1] < 0) {
            fighter.action_values[1] = 0;
        }
    }
}

__forceinline void Descend(Iku& fighter, short landing_action, float landing_x) {
    if (fighter.sequence == 0 || fighter.sequence == 1) {
        if (fighter.speed.y > 0) {
            fighter.SetSequence(2);
            float spark[3];
            DrawSparks(fighter, spark, 55, 15);
            return;
        }
        fighter.speed.y -= fighter.gravity.y;
    }
    if (fighter.sequence == 2 || fighter.sequence == 3) {
        fighter.speed.x *= 0.93f;
        if (fighter.speed.x < 2 && ++fighter.action_data[0] >= 20) {
            fighter.SetSequence(4);
            return;
        }
        fighter.gravity.y *= 0.95f;
        fighter.speed.y -= fighter.gravity.y;
    }
    if (fighter.sequence == 4 || fighter.sequence == 5) {
        fighter.speed.y -= 0.15f;
        fighter.speed.x -= 0.1f;
        if (fighter.IsLanding()) {
            fighter.SetAction(landing_action);
            fighter.position.x = landing_x;
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    fighter.Advance();
}

} // namespace iku_update
