#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/komachi.h"
#include "fighters/komachi_skills.h"
#include "fighters/story_update.h"

#include <cassert>

namespace komachi_update {

using namespace action_update;

__forceinline void StorySpirits(Komachi& fighter) {
    if (fighter.sequence == 1) {
        if (fighter.sequence_time >= 120) {
            fighter.NextSequence();
        }
        // The initial transition below sets the period before this test.
#ifndef TH123_MATCH_RETAIL_LAYOUT
        if (fighter.action_data[3] <= 0) {
            story::AdvanceStory(fighter);
            return;
        }
#endif
        assert(fighter.action_data[3] > 0);
        if (!(fighter.sequence_time % fighter.action_data[3])) {
            fighter.PlayCharacterSound(1);
            float args[3] = {0, fighter.action_data[0] * 2.0f, 0};
            fighter.action_values[2] = RandomRange(150) + 50.0f;
            fighter.action_values[0] = fighter.opponent->position.x +
                Cos(static_cast<float>(RandomRange(360))) * fighter.action_values[2];
            if (fighter.action_values[0] < -50) {
                fighter.action_values[0] = -50;
            }
            // The original clamps the preceding height, then replaces it
            // with a second, independently sampled coordinate.
            if (fighter.action_values[1] < -150) {
                fighter.action_values[1] = -150;
            }
            fighter.action_values[1] = fighter.opponent->position.y +
                Sin(static_cast<float>(RandomRange(360))) * fighter.action_values[2];
            fighter.Spawn(900, fighter.action_values[0], fighter.action_values[1],
                          fighter.direction, 1, args, 3);
            ++fighter.action_data[0];
        }
    }
    story::AdvanceStory(fighter);
    if (EnteredSequence(fighter, 1)) {
#ifndef TH123_MATCH_RETAIL_LAYOUT
        // Unrecognized levels have no period. Skip emission without
        // stopping the animation or reusing a previous action's timer.
        if (g_Difficulty < 0 || g_Difficulty > 3) {
            fighter.action_data[3] = 0;
            return;
        }
#endif
        assert(g_Difficulty >= 0 && g_Difficulty <= 3);
        switch (g_Difficulty) {
        case 3:
        case 2:
            fighter.action_data[3] = 10;
            break;
        case 1:
            fighter.action_data[3] = 15;
            break;
        case 0:
            fighter.action_data[3] = 20;
            break;
        }
    }
}

__forceinline void StoryCoins(Komachi& fighter) {
    if (fighter.action_data[0] > 0) {
        ++fighter.action_data[1];
    }
    story::AdvanceStory(fighter);
    if (EnteredFrame(fighter, 10)) {
        fighter.PlayCharacterSound(18);
        fighter.action_data[0] = 1;
        float args[3];
        CoinRing(fighter, 112, 45, 40, 13, args);
        args[2] = 6;
        fighter.Spawn(900, fighter.position.x + 112 * fighter.direction, fighter.position.y,
                      fighter.direction, 1, args, 3);
    }
}

__forceinline void AdvancePattern(Komachi& fighter) {
    if (fighter.sequence == 1 && fighter.sequence_time >= 120) {
        fighter.NextSequence();
    }
    story::AdvanceStory(fighter);
}

__forceinline void DropSeal(Komachi& fighter, float* args, float speed, float type) {
    args[0] = 0;
    args[1] = speed;
    args[2] = type;
    fighter.Spawn(901, fighter.opponent->position.x, 1000, fighter.direction, 1, args, 3);
}

__forceinline void StorySeal(Komachi& fighter) {
    AdvancePattern(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(19);
        float args[3];
        ExchangeCoins(fighter, args, false);
        args[0] = 0;
        args[1] = 10;
        args[2] = 0;
        fighter.Spawn(901, fighter.opponent->position.x, fighter.position.y,
                      fighter.direction, 1, args, 3);
        args[2] = 4;
        fighter.Spawn(901, fighter.opponent->position.x, fighter.position.y,
                      fighter.direction, -1, args, 3);
    }
    if (fighter.sequence == 2 && EnteredFrame(fighter, 3)) {
        float args[3];
        switch (g_Difficulty) {
        case 3: DropSeal(fighter, args, -80, 13); break;
        case 2: DropSeal(fighter, args, -70, 12); break;
        case 1: DropSeal(fighter, args, -60, 11); break;
        case 0: DropSeal(fighter, args, -50, 10); break;
        }
        fighter.PlayCharacterSound(53);
    }
}

__forceinline void RingSpirit(Komachi& fighter, float angle, float* args) {
    fighter.Spawn(902,
                  fighter.opponent->position.x + Cos(-angle) * 500 * fighter.direction,
        fighter.opponent->position.y + Sin(-angle) * 500 + 100, fighter.direction, 1, args, 3);
}

__forceinline void StoryRing(Komachi& fighter) {
    AdvancePattern(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(12);
        const float phase = static_cast<float>(RandomRange(360));
        const float scatter = static_cast<float>(RandomRange(20)) - 10;
        float args[3];
        float angle;
        switch (g_Difficulty) {
        case 3:
            for (float i = 0; i < 8; ++i) {
                angle = i * 45 + phase;
                args[0] = i * 45 + phase + scatter + 180;
                args[1] = 6;
                args[2] = 0;
                RingSpirit(fighter, angle, args);
            }
            for (float i = 0; i < 8; ++i) {
                angle = i * 45 + phase + 22.5f + 180;
                args[0] = i * 45 + phase + 22.5f + scatter;
                args[1] = 4;
                args[2] = 0;
                RingSpirit(fighter, angle, args);
            }
            break;
        case 2:
            for (float i = 0; i < 12; ++i) {
                angle = i * 30 + phase + 180;
                args[0] = i * 30 + phase + scatter;
                args[1] = 5;
                args[2] = 0;
                RingSpirit(fighter, angle, args);
            }
            break;
        case 1:
            for (float i = 0; i < 8; ++i) {
                angle = i * 45 + phase + 180;
                args[0] = i * 45 + phase + scatter;
                args[1] = 5;
                args[2] = 0;
                RingSpirit(fighter, angle, args);
            }
            break;
        case 0:
            for (float i = 0; i < 6; ++i) {
                angle = i * 60 + phase + 180;
                args[0] = i * 60 + phase + scatter;
                args[1] = 5;
                args[2] = 0;
                RingSpirit(fighter, angle, args);
            }
            break;
        }
    }
}

__forceinline void StoryExchange(Komachi& fighter) {
    if (fighter.sequence == 3) {
        fighter.CheckLedge();
    }
    if (fighter.Advance()) {
        fighter.SetAction(704);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 2)) {
        float args[3] = {0, 0, 0};
        ExchangeMarker(fighter, args, false, -1, 930);
        args[1] = 1;
        ExchangeMarker(fighter, args, false, -1, 930);
    }
    if (EnteredSequence(fighter, 2)) {
        SwapPlaces(fighter, true);
    }
    if (EnteredSequence(fighter, 3)) {
        if (fighter.IsGrounded()) {
            fighter.SetAction(Character::kStoryIdle);
        } else {
            fighter.SetAction(704);
        }
    }
    if (EnteredSequence(fighter, 4)) {
        fighter.SetAction(Character::kStoryIdle);
        return;
    }
    if (fighter.sequence == 4 && EnteredFrame(fighter, 1)) {
        fighter.gravity.y = 0.5f;
    }
}

__forceinline void StoryEntrance(Komachi& fighter, bool story_side) {
    if (fighter.sequence <= 2) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(3);
            fighter.PlayCommonSound(30);
            fighter.position.y = fighter.GroundHeight();
            fighter.speed.y = 0;
            return;
        }
    }
    if (fighter.sequence == 3) {
        const float target = story_side ? 800.0f : 480.0f;
        fighter.speed.x -= 0.75f;
        if (fighter.speed.x < 0) {
            fighter.speed.x = 0;
            fighter.position.x = target;
        }
        if (story_side ? fighter.position.x < target : fighter.position.x > target) {
            fighter.position.x = target;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(story_side ? Character::kStoryIdle : Character::kIdle);
    }
}

} // namespace komachi_update
