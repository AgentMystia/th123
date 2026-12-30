#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/chirno.h"
#include "fighters/story_update.h"

namespace chirno_update {

using namespace action_update;

__forceinline void Story710(Chirno& fighter) {
    fighter.CheckLedge();
    if (fighter.sequence <= 1) {
        fighter.speed.x *= 0.98f;
        fighter.speed.y *= 0.98f;
    }
    if (fighter.sequence == 1) {
        if (fighter.action_data[0] == 0) {
            if (fighter.sequence_time <= fighter.action_data[1]) {
#ifdef TH123_MATCH_RETAIL_LAYOUT
                int interval;
#else
                int interval = 2;
#endif
                switch (g_Difficulty) {
                case 3:
                    interval = 2;
                    break;
                case 2:
                    interval = 3;
                    break;
                case 1:
                    interval = 4;
                    break;
                case 0:
                    interval = 5;
                    break;
                }
                if (fighter.sequence_time % interval == 0) {
                    fighter.PlayCharacterSound(5);
                    float params[3] = {static_cast<float>(-60.0 - static_cast<float>(RandomRange(60))),
                                       static_cast<float>(RandomRange(25) * 0.1f + 17.5),
                                       5.0f};
                    fighter.Spawn(900, fighter.position.x + 50.0 - static_cast<float>(RandomRange(100)),
                                  fighter.position.y + 170.0 + static_cast<float>(RandomRange(100)),
                                  fighter.direction, 1, params, 3);
                    params[2] = 4.0f;
                    fighter.Spawn(900, fighter.position.x, fighter.position.y + 220.0,
                                  fighter.direction, 1, params, 3);
                }
            }
            if (fighter.sequence_time >= 60) {
                fighter.SetSequence(5);
                return;
            }
        }
        if (fighter.action_data[0] == 1) {
            if (fighter.sequence_time <= 60 && fighter.sequence_time % 4 == 0) {
                float params[3];
                params[0] = static_cast<float>(RandomRange(360));
                params[1] = static_cast<float>(static_cast<float>(RandomRange(400)) + 200.0);
                params[2] = static_cast<float>(10.0 + (RandomRange(100) < 50 ? 0 : 1));
                fighter.Spawn(900,
                              fighter.position.x + Cos(-params[0]) * params[1] * fighter.direction,
                              fighter.position.y + 220.0 + Sin(-params[0]) * params[1],
                              fighter.direction, 1, params, 3);
            }
            if (fighter.sequence_time >= 120) {
                fighter.TrackOpponent(45.0f, -45.0f);
                fighter.TurnKeepingSpeed();
                fighter.NextSequence();
                return;
            }
        }
    }
    if (fighter.sequence == 3) {
#ifdef TH123_MATCH_RETAIL_LAYOUT
        int end_time;
        int interval;
#else
        int end_time = 60;
        int interval = 2;
#endif
        switch (g_Difficulty) {
        case 3:
            end_time = 60;
            interval = 2;
            break;
        case 2:
            end_time = 40;
            interval = 3;
            break;
        case 1:
            end_time = 25;
            interval = 3;
            break;
        case 0:
            end_time = 15;
            interval = 3;
            break;
        }
        if (fighter.sequence_time <= end_time && fighter.sequence_time % interval == 0) {
            fighter.PlayCharacterSound(5);
            float params[3] = {static_cast<float>(static_cast<float>(RandomRange(40)) + fighter.aim_angle - 20.0),
                               static_cast<float>(static_cast<float>(RandomRange(30)) + 5.0),
                               6.0f};
            fighter.Spawn(900, fighter.position.x + 65 * fighter.direction,
                          fighter.position.y + 117, fighter.direction, 1, params, 3);
            params[2] = 4.0f;
            fighter.Spawn(900, fighter.position.x + 65 * fighter.direction,
                          fighter.position.y + 117, fighter.direction, 1, params, 3);
        }
        if (fighter.sequence_time >= 90) {
            fighter.NextSequence();
            return;
        }
    }
    story::AdvanceStory(fighter);
    if (EnteredSequence(fighter, 1)) {
        float params[3] = {0, 0, 0};
        fighter.Spawn(900, fighter.position.x, fighter.position.y + 220.0,
                      fighter.direction, 1, params, 3);
        fighter.action_data[0] = 0;
        if (RandomRange(100) >= 50) {
            fighter.action_data[0] = 1;
        }
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[1] = 60;
            break;
        case 2:
            fighter.action_data[1] = 50;
            break;
        case 1:
            fighter.action_data[1] = 40;
            break;
        case 0:
            fighter.action_data[1] = 30;
            break;
        }
    }
    if (EnteredSequence(fighter, 5)) {
        if (fighter.opponent->hp <= 0) {
            fighter.SetAction(Character::kFalling);
        } else {
            fighter.SetAction(715);
        }
    }
}

__forceinline void Story711(Chirno& fighter) {
    if (fighter.sequence <= 1) {
        fighter.speed.x *= 0.98f;
        fighter.speed.y *= 0.98f;
    }
    if (fighter.sequence == 1) {
        if (fighter.action_data[0] == 0) {
            if (fighter.sequence_time <= fighter.action_data[1]) {
#ifdef TH123_MATCH_RETAIL_LAYOUT
                int interval;
#else
                int interval = 2;
#endif
                switch (g_Difficulty) {
                case 3:
                    interval = 2;
                    break;
                case 2:
                    interval = 3;
                    break;
                case 1:
                    interval = 4;
                    break;
                case 0:
                    interval = 5;
                    break;
                }
                if (fighter.sequence_time % interval == 0 && fighter.sequence_time >= 30) {
                    fighter.PlayCharacterSound(5);
                    float params[3] = {static_cast<float>(-60.0 - static_cast<float>(RandomRange(60))),
                                       static_cast<float>(RandomRange(20) * 0.1f + 10.0),
                                       5.0f};
                    fighter.Spawn(900, fighter.position.x + 50.0 - static_cast<float>(RandomRange(100)),
                                  fighter.position.y + 170.0 + static_cast<float>(RandomRange(100)),
                                  fighter.direction, 1, params, 3);
                    params[2] = 4.0f;
                    fighter.Spawn(900, fighter.position.x, fighter.position.y + 220.0,
                                  fighter.direction, 1, params, 3);
                }
            }
            if (fighter.sequence_time >= 90) {
                fighter.SetSequence(5);
                return;
            }
        }
        if (fighter.action_data[0] == 1) {
            if (fighter.sequence_time <= 60 && fighter.sequence_time % 4 == 0) {
                float params[3];
                params[0] = static_cast<float>(RandomRange(360));
                params[1] = static_cast<float>(static_cast<float>(RandomRange(400)) + 200.0);
                params[2] = static_cast<float>(10.0 + (RandomRange(100) < 50 ? 0 : 1));
                fighter.Spawn(900,
                              fighter.position.x + Cos(-params[0]) * params[1] * fighter.direction,
                              fighter.position.y + 220.0 + Sin(-params[0]) * params[1],
                              fighter.direction, 1, params, 3);
            }
            if (fighter.sequence_time >= 120) {
                fighter.TrackOpponent(45.0f, -45.0f);
                fighter.TurnKeepingSpeed();
                fighter.NextSequence();
                return;
            }
        }
    }
    if (fighter.sequence == 3) {
#ifdef TH123_MATCH_RETAIL_LAYOUT
        int end_time;
        int interval;
        int extra_speed;
#else
        int end_time = 60;
        int interval = 2;
        int extra_speed = 10;
#endif
        switch (g_Difficulty) {
        case 3:
            end_time = 60;
            interval = 2;
            extra_speed = 10;
            break;
        case 2:
            end_time = 40;
            interval = 3;
            extra_speed = 7;
            break;
        case 1:
            end_time = 25;
            interval = 3;
            extra_speed = 7;
            break;
        case 0:
            end_time = 15;
            interval = 3;
            extra_speed = 0;
            break;
        }
        if (fighter.sequence_time <= end_time && fighter.sequence_time % interval == 0) {
            fighter.PlayCharacterSound(5);
            float params[3] = {static_cast<float>(static_cast<float>(RandomRange(40)) + fighter.aim_angle - 20.0),
                               static_cast<float>(static_cast<float>(RandomRange(extra_speed + 20)) + 5.0),
                               6.0f};
            fighter.Spawn(900, fighter.position.x + 65 * fighter.direction,
                          fighter.position.y + 117, fighter.direction, 1, params, 3);
            params[2] = 4.0f;
            fighter.Spawn(900, fighter.position.x + 65 * fighter.direction,
                          fighter.position.y + 117, fighter.direction, 1, params, 3);
        }
        if (fighter.sequence_time >= 90) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.Advance()) {
        if (fighter.opponent->hp <= 0) {
            fighter.SetAction(Character::kFalling);
        } else {
            fighter.SetAction(715);
        }
    }
    if (EnteredSequence(fighter, 1)) {
        float params[3] = {0, 0, 0};
        fighter.Spawn(900, fighter.position.x, fighter.position.y + 220.0,
                      fighter.direction, 1, params, 3);
        fighter.action_data[0] = 0;
        if (RandomRange(100) >= 50) {
            fighter.action_data[0] = 1;
        }
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[1] = 60;
            break;
        case 2:
            fighter.action_data[1] = 50;
            break;
        case 1:
            fighter.action_data[1] = 40;
            break;
        case 0:
            fighter.action_data[1] = 30;
            break;
        }
    }
    if (EnteredSequence(fighter, 5)) {
        if (fighter.opponent->hp <= 0) {
            fighter.SetAction(Character::kFalling);
        } else {
            fighter.SetAction(715);
        }
    }
}

__forceinline void Story715(Chirno& fighter) {
    if (fighter.Advance()) {
        if (fighter.action_data[0] == 1) {
            if (fighter.counters[2] > 0) {
                fighter.SetAction(Character::kFalling);
                return;
            }
            fighter.counters[3] = static_cast<short>(RandomRange(3) + 1);
            fighter.counters[2] = 0;
            fighter.SetAction(712);
            return;
        }
        if (fighter.opponent->hp <= 0) {
            fighter.SetAction(Character::kFalling);
            return;
        }
        if (fighter.counters[2] >= 600) {
            fighter.counters[3] = static_cast<short>(RandomRange(3) + 1);
            fighter.counters[2] = 0;
            fighter.SetAction(712);
            return;
        }
        fighter.SetAction(711);
        return;
    }
    if (fighter.sequence == 1) {
        fighter.speed.x = (fighter.action_values[1] - fighter.position.x) * fighter.direction * 0.05f;
        fighter.speed.y = (fighter.action_values[0] - fighter.position.y) * 0.05f;
        if (fighter.sequence_time >= 60) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2) {
        fighter.speed.x *= 0.92f;
        fighter.speed.y *= 0.92f;
    }
    if (EnteredSequence(fighter, 1)) {
        if (fighter.position.y > fighter.GroundHeight()) {
            if (RandomRange(100) <= 50) {
                fighter.action_data[0] = 1;
                fighter.action_values[0] = 0;
                fighter.action_values[1] = static_cast<float>(RandomRange(1080)) + 100.0;
            } else {
                fighter.action_data[0] = 0;
                fighter.action_values[0] = static_cast<float>(RandomRange(250)) + 50.0;
                fighter.action_values[1] = static_cast<float>(RandomRange(1080)) + 100.0;
            }
        } else {
            fighter.action_data[0] = 0;
            fighter.action_values[0] = static_cast<float>(RandomRange(100)) + 150.0;
            fighter.action_values[1] = static_cast<float>(RandomRange(1080)) + 100.0;
        }
        if (fighter.position.x > fighter.action_values[1]) {
            fighter.direction = -1;
        } else {
            fighter.direction = 1;
        }
    }
}

__forceinline void StoryIceSpiralVolley(Chirno& fighter, float speed_tag) {
    fighter.TrackOpponent(360.0f, -360.0f);
    float offset = 0;
    while (offset < fighter.action_values[1]) {
        fighter.PlayCharacterSound(5);
        float count = 0;
        while (count < fighter.action_data[2]) {
            float params[3];
            params[0] = static_cast<float>(
                (offset - (fighter.action_values[1] - 1) * 0.5) * fighter.action_values[0] +
                fighter.aim_angle + count * (360 / fighter.action_data[2]));
            params[1] = 10.0f;
            params[2] = speed_tag;
            fighter.Spawn(910,
                          fighter.position.x + Cos(-params[0]) * 50.0 * fighter.direction,
                          fighter.position.y + 100.0 + Sin(-params[0]) * 50.0,
                          fighter.direction, 1, params, 3);
            params[2] = 4.0f;
            fighter.Spawn(910,
                          fighter.position.x + Cos(-params[0]) * 50.0 * fighter.direction,
                          fighter.position.y + 100.0 + Sin(-params[0]) * 50.0,
                          fighter.direction, 1, params, 3);
            count += 1;
        }
        offset += 1;
    }
}

// The animation normally sets the interval when it enters sequence 1.
// Synthetic or incomplete patterns may have no interval to divide by.
__forceinline bool SpiralDue(const Chirno& fighter) {
#ifndef TH123_MATCH_RETAIL_LAYOUT
    if (fighter.action_data[0] <= 0) {
        return false;
    }
#endif
    return fighter.sequence_time % fighter.action_data[0] == 0;
}

__forceinline void Story720(Chirno& fighter) {
    fighter.CheckLedge();
    if (fighter.sequence <= 1) {
        fighter.speed.x *= 0.98f;
        fighter.speed.y *= 0.98f;
    }
    if (fighter.sequence == 1) {
        if (SpiralDue(fighter) && fighter.action_data[1] > 0) {
            --fighter.action_data[1];
            StoryIceSpiralVolley(fighter, 5.0f);
            if (fighter.action_data[1] <= 0) {
                fighter.NextSequence();
                return;
            }
        }
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= 120) {
        fighter.NextSequence();
        return;
    }
    if (fighter.Advance()) {
        fighter.SetAction(725);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        float params[3] = {0, 0, 0};
        fighter.Spawn(910, fighter.position.x, fighter.position.y + 100.0,
                      fighter.direction, 1, params, 3);
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 60;
            fighter.action_data[1] = 3;
            fighter.action_data[2] = 4;
            fighter.action_values[1] = 3.0f;
            fighter.action_values[0] = 15.0f;
            break;
        case 2:
            fighter.action_data[0] = 75;
            fighter.action_data[1] = 3;
            fighter.action_data[2] = 3;
            fighter.action_values[1] = 3.0f;
            fighter.action_values[0] = 15.0f;
            break;
        case 1:
            fighter.action_data[0] = 75;
            fighter.action_data[1] = 2;
            fighter.action_data[2] = 3;
            fighter.action_values[1] = 1.0f;
            fighter.action_values[0] = 0;
            break;
        case 0:
            fighter.action_data[0] = 90;
            fighter.action_data[1] = 2;
            fighter.action_data[2] = 3;
            fighter.action_values[1] = 1.0f;
            fighter.action_values[0] = 0;
            break;
        }
    }
}

__forceinline void DriftStoryCenter(Chirno& fighter) {
    if (fighter.position.x > 640.0f) {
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
    if (fighter.speed.x > 6.0f) {
        fighter.speed.x = 6.0f;
    }
    if (fighter.speed.x < -6.0f) {
        fighter.speed.x = -6.0f;
    }
    if (fighter.position.y < 150.0f) {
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

__forceinline void Story721(Chirno& fighter) {
    DriftStoryCenter(fighter);
    if (fighter.sequence == 1 && SpiralDue(fighter) && fighter.action_data[1] > 0) {
        --fighter.action_data[1];
        StoryIceSpiralVolley(fighter, 6.0f);
        if (fighter.action_data[1] <= 0) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2 && fighter.sequence_time >= 120) {
        fighter.NextSequence();
        return;
    }
    if (fighter.Advance()) {
        fighter.SetAction(725);
        fighter.counters[2] = 120;
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        float params[3] = {0, 0, 0};
        fighter.Spawn(910, fighter.position.x, fighter.position.y + 100.0,
                      fighter.direction, 1, params, 3);
        switch (g_Difficulty) {
        case 3:
            fighter.action_data[0] = 60;
            fighter.action_data[1] = 3;
            fighter.action_data[2] = 15;
            fighter.action_values[1] = 1.0f;
            fighter.action_values[0] = 24.0f;
            break;
        case 2:
            fighter.action_data[0] = 70;
            fighter.action_data[1] = 3;
            fighter.action_data[2] = 12;
            fighter.action_values[1] = 1.0f;
            fighter.action_values[0] = 30.0f;
            break;
        case 1:
            fighter.action_data[0] = 75;
            fighter.action_data[1] = 2;
            fighter.action_data[2] = 10;
            fighter.action_values[1] = 1.0f;
            fighter.action_values[0] = 36.0f;
            break;
        case 0:
            fighter.action_data[0] = 90;
            fighter.action_data[1] = 2;
            fighter.action_data[2] = 6;
            fighter.action_values[1] = 1.0f;
            fighter.action_values[0] = 60.0f;
            break;
        }
    }
}

__forceinline void Story725(Chirno& fighter) {
    fighter.TurnKeepingSpeed();
    DriftStoryCenter(fighter);
    if (fighter.Advance()) {
        fighter.SetAction(725);
    }
}

__forceinline void Story770(Chirno& fighter) {
    AdvanceOrIdle(fighter);
    if (fighter.sequence == 0 && !fighter.frame_time && fighter.frame == 3) {
        fighter.story_card_captured = true;
        fighter.ShowStoryCard(-1);
        fighter.SetSpellBackground(0, -1);
        fighter.accumulated_damage = 0;
        fighter.RestoreHealth();
        fighter.flag_868 = true;
        fighter.counters[4] = 0;
        fighter.counters[story::kStep] = 1;
        fighter.counters[1] = 0;
        fighter.counters[story::kTimer] = 0;
        fighter.counters[0] = 0;
        fighter.PlayCommonSound(23);
        fighter.story_armor_state = 1;
        fighter.story_armor_icon = 1;
        float params[3] = {0, 0, 0};
        fighter.Spawn(1201, 180.0f, 130.0f, 1, 2, params, 3);
        params[2] = 1.0f;
        fighter.Spawn(1202, fighter.position.x, fighter.position.y + 100.0,
                      fighter.direction, -1, params, 3);
    }
}

__forceinline void Story780(Chirno& fighter) {
    fighter.action_values[0] += 5.0;
    fighter.speed.x = Cos(fighter.action_values[0]) * 3.0;
    if (fighter.speed.x > 0) {
        fighter.direction = 1;
    } else {
        fighter.direction = -1;
        fighter.speed.x *= -1.0;
    }
    if (fighter.Advance()) {
        fighter.SetAction(780);
    }
}

__forceinline void Story795(Chirno& fighter) {
    if (fighter.sequence == 0) {
        fighter.speed.y -= 0.3f;
        if (fighter.IsLanding()) {
            fighter.SetSequence(1);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
    }
}

__forceinline void Story797(Chirno& fighter) {
    if (fighter.sequence == 0) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.NextSequence();
            fighter.position.y = fighter.GroundHeight();
            fighter.speed.y = 0;
            return;
        }
    }
    if (fighter.sequence == 1) {
        BrakeForward(fighter, 1.0f);
        if (fighter.position.x > 480.0) {
            fighter.position.x = 480.0f;
        }
    }
    AdvanceOrIdle(fighter);
}

__forceinline void Story798(Chirno& fighter) {
    if (fighter.sequence == 0) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.NextSequence();
            fighter.position.y = fighter.GroundHeight();
            fighter.speed.y = 0;
            return;
        }
    }
    if (fighter.sequence == 1) {
        fighter.speed.x -= 0.75;
        if (fighter.speed.x <= 0) {
            fighter.speed.x = 0;
            if (++fighter.action_data[0] >= 2) {
                fighter.NextSequence();
                fighter.speed.x = -5.0f;
                fighter.speed.y = 5.0f;
            }
        }
    }
    if (fighter.sequence == 2 || fighter.sequence == 3) {
        fighter.speed.y -= 0.25;
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(4);
            fighter.PlayCommonSound(30);
            fighter.position.x = 800.0f;
            return;
        }
    }
    story::AdvanceStory(fighter);
}

} // namespace chirno_update
