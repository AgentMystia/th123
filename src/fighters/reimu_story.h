#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/reimu.h"
#include "fighters/story_motion.h"
#include "fighters/story_update.h"

namespace reimu_update {

using namespace action_update;

__forceinline void StorySealTiming(Reimu& fighter, bool air) {
    switch (g_Difficulty) {
    case 3:
        fighter.action_data[0] = air ? 60 : 10;
        fighter.action_data[1] = 45;
        fighter.action_values[0] = 8;
        fighter.action_values[1] = 13;
        break;
    case 2:
        fighter.action_data[0] = air ? 90 : 20;
        fighter.action_data[1] = 45;
        fighter.action_values[0] = 6;
        fighter.action_values[1] = 15;
        break;
    case 1:
        fighter.action_data[0] = air ? 120 : 30;
        fighter.action_data[1] = 45;
        fighter.action_values[0] = 4;
        fighter.action_values[1] = 20;
        break;
    case 0:
        fighter.action_data[0] = air ? 150 : 30;
        fighter.action_data[1] = 60;
        fighter.action_values[0] = 3;
        fighter.action_values[1] = 20;
        break;
    }
}

// The story seals use the sine of the firing angle for both coordinates.
__forceinline void StorySeal(Reimu& fighter, short id, float* parameters, int count, float radius) {
    fighter.Spawn(id,
                  fighter.position.x + fighter.direction *
                      (fighter.attack_frame->effect_x + Sin(-parameters[0]) * radius),
                  fighter.position.y - fighter.attack_frame->effect_y + Sin(-parameters[0]) * radius,
                  fighter.direction, 1, parameters, count);
}

__forceinline void GroundStorySeals(Reimu& fighter) {
    fighter.PlayCharacterSound(4);
    fighter.action_values[1] = 45.0f - RandomRange(90);
    for (float i = 0; i < fighter.action_values[0]; ++i) {
        float parameters[4];
        parameters[0] = fighter.action_values[1] - i * fighter.action_values[1];
        parameters[1] = RandomRange(25) * 0.1f + 7.5f;
        parameters[2] = 0;
        parameters[3] = RandomRange(20) + 20.0f;
        StorySeal(fighter, 900, parameters, 4, 150);
    }
}

__forceinline void JumpStorySeals(Reimu& fighter) {
    fighter.TurnKeepingSpeed();
    fighter.PlayCharacterSound(3);
    fighter.speed.x = -6;
    fighter.speed.y = 7.5f;
    fighter.gravity.y = 0.2f;
    fighter.TrackOpponent(75, 25);
    float parameters[] = {fighter.aim_angle, 0, 0};
    StorySeal(fighter, 901, parameters, 3, 100);
    parameters[2] = 1;
    StorySeal(fighter, 901, parameters, 3, 100);
}

__forceinline void FloatTowardCenter(Reimu& fighter) {
    if (fighter.position.x > 640) {
        if (fighter.direction == 1) {
            fighter.speed.x -= 0.03f;
        } else {
            fighter.speed.x += 0.03f;
        }
    } else {
        if (fighter.direction == 1) {
            fighter.speed.x += 0.03f;
        } else {
            fighter.speed.x -= 0.03f;
        }
    }
    if (fighter.speed.x > 6) {
        fighter.speed.x = 6;
    }
    if (fighter.speed.x < -6) {
        fighter.speed.x = -6;
    }
    if (fighter.position.y < 150) {
        fighter.speed.y += 0.0125f;
    } else {
        fighter.speed.y -= 0.0125f;
    }
    if (fighter.speed.y > 2.5f) {
        fighter.speed.y = 2.5f;
    }
    if (fighter.speed.y < -2.5f) {
        fighter.speed.y = -2.5f;
    }
}

__forceinline void FloatingSparks(Reimu& fighter) {
    if (fighter.sequence_time % 2 == 0 && fighter.sequence_time <= fighter.action_data[0] - 60) {
        float parameters[3];
        parameters[0] = static_cast<float>(RandomRange(360));
        parameters[1] = RandomRange(400) + 200.0f;
        parameters[2] = static_cast<float>(RandomRange(3));
        fighter.Spawn(970,
                      fighter.position.x + fighter.direction *
                          (fighter.attack_frame->effect_x + Cos(-parameters[0]) * parameters[1]),
                      fighter.position.y - fighter.attack_frame->effect_y +
                          Sin(-parameters[0]) * parameters[1],
                      fighter.direction, 1, parameters, 3);
    }
}

__forceinline void StartFloatingSeals(Reimu& fighter) {
    switch (g_Difficulty) {
#ifndef TH123_MATCH_RETAIL_LAYOUT
    default:
        // The firing offsets use half the seal count as a divisor.
        return;
#endif
    case 3:
        fighter.action_data[0] = 420;
        fighter.action_values[0] = 12;
        fighter.action_values[1] = 8;
        break;
    case 2:
        fighter.action_data[0] = 420;
        fighter.action_values[0] = 10;
        fighter.action_values[1] = 6;
        break;
    case 1:
        fighter.action_data[0] = 480;
        fighter.action_values[0] = 8;
        fighter.action_values[1] = 4;
        break;
    case 0:
        fighter.action_data[0] = 480;
        fighter.action_values[0] = 6;
        fighter.action_values[1] = 2;
        break;
    }
    fighter.PlayCharacterSound(8);
    for (float i = 0; i < fighter.action_values[0]; ++i) {
        float parameters[4];
        parameters[0] = 360 / fighter.action_values[0] * i;
        parameters[1] = 0;
        parameters[2] = static_cast<int>(i) % 3 + 3.0f;
        parameters[3] = static_cast<int>(i) % (static_cast<int>(fighter.action_values[0]) / 2) *
                        480.0f / fighter.action_values[0];
        StorySeal(fighter, 910, parameters, 4, 100);
    }
    fighter.speed.x = RandomRange(7) - 3.0f;
    fighter.speed.y = static_cast<float>(RandomRange(4));
}

__forceinline void WrapStoryFlight(Reimu& fighter) {
    if (fighter.position.x < -100 && fighter.direction == 1) {
        fighter.position.x = 1380;
    }
    if (fighter.position.x > 1380 && fighter.direction == -1) {
        fighter.position.x = 100;
    }
}

__forceinline void StartStoryFlight(Reimu& fighter, bool repeat) {
    fighter.action_data[0] = static_cast<short>(RandomRange(20) + 40);
    switch (g_Difficulty) {
    case 0:
        fighter.action_data[1] = 120;
        fighter.action_values[2] = 10;
        fighter.action_data[2] = 180;
        fighter.action_values[3] = repeat ? 0.0f : 25.0f;
        break;
    case 1:
        fighter.action_data[1] = 90;
        fighter.action_values[2] = 15;
        fighter.action_data[2] = 240;
        fighter.action_values[3] = repeat ? 20.0f : 50.0f;
        break;
    case 2:
        fighter.action_data[1] = 60;
        fighter.action_values[2] = 20;
        fighter.action_data[2] = 300;
        fighter.action_values[3] = repeat ? 40.0f : 50.0f;
        break;
    case 3:
        fighter.action_data[1] = 40;
        fighter.action_values[2] = 30;
        fighter.action_data[2] = 360;
        fighter.action_values[3] = 60;
        break;
    }
    if (fighter.position.y <= 240) {
        fighter.action_values[0] = (repeat ? -174.0f : -172.0f) - RandomRange(repeat ? 5 : 6);
    } else {
        fighter.action_values[0] = RandomRange(repeat ? 5 : 6) + (repeat ? 174.0f : 172.0f);
    }
}

__forceinline void CrossPattern(Reimu& fighter, float* parameters, float angle) {
    for (float i = 0; i < 4; ++i) {
        parameters[0] = i * 90 + angle;
        parameters[1] = fighter.action_values[2];
        parameters[2] = 0;
        parameters[3] = fighter.action_data[2];
        fighter.Spawn(920, fighter.position.x + fighter.direction * 18, fighter.position.y + 120,
                      fighter.direction, 1, parameters, 4);
    }
}

__forceinline void NewCrossPattern(Reimu& fighter) {
    fighter.PlayCharacterSound(23);
    const float angle = static_cast<float>(RandomRange(360));
    float parameters[4];
    CrossPattern(fighter, parameters, angle);
}

__forceinline void FlightSparks(Reimu& fighter, float* parameters) {
    for (float i = 0; i < fighter.action_values[3]; ++i) {
        parameters[0] = static_cast<float>(RandomRange(360));
        parameters[1] = RandomRange(26) + 4.0f;
        parameters[2] = static_cast<float>(RandomRange(4));
        fighter.Spawn(922, fighter.position.x + fighter.direction * 18, fighter.position.y + 120,
                      fighter.direction, 1, parameters, 4);
    }
}

__forceinline void StoryFlightVolley(Reimu& fighter) {
    if (!fighter.sequence_time) {
        fighter.PlayCharacterSound(23);
        const float angle = static_cast<float>(RandomRange(360));
        float parameters[4];
        if (!fighter.counters[5]) {
            CrossPattern(fighter, parameters, angle);
            FlightSparks(fighter, parameters);
            fighter.counters[5] = 1;
        } else {
            // These sparks precede the cross. The object still copies four
            // slots, but only the first three have been filled on this path.
#ifndef TH123_MATCH_RETAIL_LAYOUT
            parameters[3] = 0;
#endif
            FlightSparks(fighter, parameters);
            if (g_Difficulty != 0) {
                NewCrossPattern(fighter);
            }
            fighter.counters[5] = 0;
        }
    }
    if (fighter.sequence_time == 20 && (g_Difficulty == 2 || g_Difficulty == 3)) {
        NewCrossPattern(fighter);
    }
    if (fighter.sequence_time == 40 && g_Difficulty == 3) {
        NewCrossPattern(fighter);
    }
}

__forceinline void StoryBarrier(Reimu& fighter, short id, float* parameters) {
    fighter.Spawn(id, fighter.position.x + fighter.direction * fighter.attack_frame->effect_x,
                  fighter.position.y - fighter.attack_frame->effect_y,
                  fighter.direction, 1, parameters, 3);
}

__forceinline void LongBarrier(Reimu& fighter) {
    switch (g_Difficulty) {
    case 3:
        fighter.action_data[0] = 180;
        fighter.action_data[2] = 120;
        break;
    case 2:
        fighter.action_data[0] = 210;
        fighter.action_data[2] = 120;
        break;
    case 1:
        fighter.action_data[0] = 240;
        fighter.action_data[2] = 150;
        break;
    case 0:
        fighter.action_data[0] = 270;
        fighter.action_data[2] = 180;
        break;
    }
    fighter.SetSequence(2);
    float parameters[] = {0, 0, 0};
    if (g_Difficulty == 3) {
        StoryBarrier(fighter, 933, parameters);
    } else if (g_Difficulty == 2) {
        StoryBarrier(fighter, 932, parameters);
    } else {
        StoryBarrier(fighter, 931, parameters);
    }
    fighter.counters[story::kTimer] = 480;
}

__forceinline void StartBarrierSeries(Reimu& fighter) {
    switch (g_Difficulty) {
    case 3:
        fighter.action_data[0] = 120;
        fighter.action_values[0] = 4;
        fighter.action_data[1] = 4;
        fighter.action_data[2] = 120;
        break;
    case 2:
        fighter.action_data[0] = 120;
        fighter.action_values[0] = 3;
        fighter.action_data[1] = 9;
        fighter.action_data[2] = 120;
        break;
    case 1:
        fighter.action_data[0] = 180;
        fighter.action_values[0] = 3;
        fighter.action_data[1] = 14;
        fighter.action_data[2] = 180;
        break;
    case 0:
        fighter.action_data[0] = 180;
        fighter.action_values[0] = 3;
        fighter.action_data[1] = 14;
        fighter.action_data[2] = 210;
        break;
    }
}

__forceinline void NextBarrier(Reimu& fighter) {
    float parameters[] = {0, 0, 0};
    StoryBarrier(fighter, 930, parameters);
    --fighter.action_values[0];
}

__forceinline void StoryDebris(Reimu& fighter) {
    float parameters[3];
    parameters[0] = -static_cast<float>(RandomRange(90)) - 45;
    parameters[1] = RandomRange(10) + 6.0f;
    parameters[2] = 0;
    fighter.Spawn(971, fighter.position.x + RandomRange(150) - 75,
                  fighter.position.y + RandomRange(50) - 25, fighter.direction,
                  static_cast<char>(1 - (RandomRange(100) <= 75) * 2), parameters, 3);
    parameters[0] = -static_cast<float>(RandomRange(360));
    parameters[1] = RandomRange(10) + 6.0f;
    parameters[2] = 1;
    // The original takes the sine of the comparison result here.
    fighter.Spawn(971, fighter.position.x + RandomRange(150) - 75, fighter.position.y,
                  fighter.direction, static_cast<char>(1 - 2 * Sin(parameters[0] > 0)),
                  parameters, 3);
}

} // namespace reimu_update
