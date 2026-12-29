#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/sanae.h"
#include "fighters/sanae_update.h"
#include "fighters/story_defense.h"

namespace sanae_update {

using namespace action_update;

__forceinline void StoryEntrance(Sanae& fighter, bool opponent) {
    if (!fighter.sequence) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.NextSequence();
            fighter.position.y = fighter.GroundHeight();
            fighter.speed.y = 0;
            return;
        }
    }
    if (fighter.sequence == 1) {
        fighter.speed.x -= 1;
        if (opponent) {
            if (fighter.speed.x <= 0) {
                fighter.speed.x = 0;
            }
            if (fighter.position.x < 800) {
                fighter.position.x = 800;
            }
        } else {
            if (fighter.speed.x < 0) {
                fighter.speed.x = 0;
            }
            if (fighter.position.x > 480) {
                fighter.position.x = 480;
            }
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
    }
}

// All four story attacks draw two rings of particles while charging.
// The second ring stops 30 ticks before the turn toward the opponent.
__forceinline void ChargeParticle(Sanae& fighter) {
    float parameters[] = {static_cast<float>(RandomRange(360)), RandomRange(400) + 200.0f,
                          static_cast<float>(RandomRange(100) >= 50)};
    AnchorOrbit(fighter, 970, parameters);
}

__forceinline bool ChargeStory(Sanae& fighter, short first) {
    if (fighter.sequence == first && fighter.sequence_time % 2 == 0) {
        ChargeParticle(fighter);
    }
    if (fighter.sequence == first + 1) {
        if (fighter.sequence_time % 2 == 0 &&
            fighter.sequence_time <= fighter.action_data[0] - 30) {
            ChargeParticle(fighter);
        }
        if (fighter.sequence_time >= fighter.action_data[0]) {
            fighter.NextSequence();
            fighter.TurnKeepingSpeed();
            return true;
        }
    }
    return false;
}

__forceinline void ArcShot(Sanae& fighter, short action, float radius, float (&parameters)[3]) {
    fighter.Spawn(action,
                  fighter.position.x +
                      (fighter.attack_frame->effect_x + Cos(-parameters[0]) * radius) *
                          fighter.direction,
                  fighter.position.y - fighter.attack_frame->effect_y +
                      Sin(-parameters[0]) * radius,
                  fighter.direction, 1, parameters, 3);
}

__forceinline bool StoryAirMotion(Sanae& fighter) {
    if (!fighter.sequence || fighter.sequence == 9) {
        fighter.CheckLedge();
    } else if (fighter.sequence >= 7) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(9);
            return true;
        }
    } else {
        fighter.speed.y -= 0.35f;
        if (fighter.speed.y < 0.5f) {
            fighter.speed.y = 0.5f;
        }
        fighter.speed.x *= 0.98f;
    }
    return false;
}

__forceinline void LaunchStory(Sanae& fighter) {
    fighter.TurnKeepingSpeed();
    if (fighter.position.x > 640) {
        if (fighter.direction == 1) {
            fighter.speed.x = -static_cast<float>(RandomRange(18));
        } else {
            fighter.speed.x = static_cast<float>(RandomRange(18));
        }
    } else {
        if (fighter.direction == 1) {
            fighter.speed.x = static_cast<float>(RandomRange(18));
        } else {
            fighter.speed.x = -static_cast<float>(RandomRange(18));
        }
    }
    fighter.speed.y = RandomRange(50) * 0.1f + 12.5f;
    fighter.gravity.y = 0.2f;
}

__forceinline void StorySpread(Sanae& fighter, bool air) {
    if (air) {
        if (StoryAirMotion(fighter)) {
            return;
        }
    } else {
        fighter.CheckLedge();
    }
    if (ChargeStory(fighter, air ? 3 : 0)) {
        return;
    }
    if (fighter.sequence == (air ? 6 : 3) && fighter.sequence_time > fighter.action_data[0]) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        if (air) {
            LaunchStory(fighter);
        }
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = air ? 60 : 30;
            fighter.action_values[1] = 24;
            fighter.action_values[2] = 15;
            break;
        case 2:
            fighter.action_data[0] = air ? 75 : 45;
            fighter.action_values[1] = 12;
            fighter.action_values[2] = 15;
            break;
        case 1:
            fighter.action_data[0] = air ? 90 : 60;
            fighter.action_values[1] = 7;
            fighter.action_values[2] = 20;
            break;
        case 0:
            fighter.action_data[0] = air ? 120 : 90;
            fighter.action_values[1] = 5;
            fighter.action_values[2] = 30;
            break;
        }
    }
    if (EnteredSequence(fighter, air ? 6 : 3)) {
        fighter.PlayCharacterSound(35);
        fighter.TrackOpponent(air ? 90.0f : 45.0f, air ? -90.0f : -45.0f);
        for (float i = 0; i < fighter.action_values[1]; ++i) {
            float parameters[] = {
                fighter.aim_angle + fighter.action_values[2] * i -
                    fighter.action_values[2] * fighter.action_values[1] * 0.5f,
                15, 0
            };
            ArcShot(fighter, 900, air ? 100.0f : 25.0f, parameters);
        }
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = air ? 30 : 40;
            break;
        case 2:
            fighter.action_data[0] = air ? 40 : 50;
            break;
        case 1:
            fighter.action_data[0] = air ? 50 : 60;
            break;
        case 0:
            fighter.action_data[0] = air ? 60 : 120;
            break;
        }
    }
}

__forceinline void StoryVolley(Sanae& fighter) {
    fighter.CheckLedge();
    if (ChargeStory(fighter, 0)) {
        return;
    }
    if (fighter.sequence == 3) {
        if (fighter.sequence_time % 3 == 0 && fighter.action_values[0] > 0) {
            float parameters[] = {-60.0f - RandomRange(25), RandomRange(8) + 7.5f, 0};
            ArcShot(fighter, 910, 100, parameters);
            fighter.action_values[0] -= 1;
        }
        if (fighter.sequence_time > fighter.action_data[0]) {
            fighter.NextSequence();
            return;
        }
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 30;
            fighter.action_values[0] = 6;
            break;
        case 2:
            fighter.action_data[0] = 45;
            fighter.action_values[0] = 5;
            break;
        case 1:
            fighter.action_data[0] = 60;
            fighter.action_values[0] = 4;
            break;
        case 0:
            fighter.action_data[0] = 90;
            fighter.action_values[0] = 3;
            break;
        }
    }
    if (EnteredSequence(fighter, 3)) {
        fighter.TurnKeepingSpeed();
        fighter.PlayCharacterSound(30);
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 60;
            break;
        case 2:
            fighter.action_data[0] = 60;
            break;
        case 1:
            fighter.action_data[0] = 60;
            break;
        case 0:
            fighter.action_data[0] = 120;
            break;
        }
    }
}

__forceinline void AirStoryVolley(Sanae& fighter) {
    if (StoryAirMotion(fighter) || ChargeStory(fighter, 3)) {
        return;
    }
    if (fighter.sequence == 6 && fighter.sequence_time > fighter.action_data[0]) {
        fighter.NextSequence();
        return;
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        LaunchStory(fighter);
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 90;
            fighter.action_values[1] = 11;
            fighter.action_values[2] = 25;
            break;
        case 2:
            fighter.action_data[0] = 90;
            fighter.action_values[1] = 9;
            fighter.action_values[2] = 25;
            break;
        case 1:
            fighter.action_data[0] = 120;
            fighter.action_values[1] = 7;
            fighter.action_values[2] = 30;
            break;
        case 0:
            fighter.action_data[0] = 120;
            fighter.action_values[1] = 5;
            fighter.action_values[2] = 30;
            break;
        }
    }
    if (fighter.sequence == 5 && EnteredFrame(fighter, 2)) {
        fighter.PlayCharacterSound(30);
        for (float i = 0; i < fighter.action_values[1]; ++i) {
            float parameters[] = {
                90 + fighter.action_values[2] * i -
                    fighter.action_values[2] * fighter.action_values[1] * 0.5f +
                    10 - RandomRange(20),
                6, 0
            };
            ArcShot(fighter, 910, 100, parameters);
        }
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 60;
            break;
        case 2:
            fighter.action_data[0] = 60;
            break;
        case 1:
            fighter.action_data[0] = 90;
            break;
        case 0:
            fighter.action_data[0] = 90;
            break;
        }
    }
}

} // namespace sanae_update
