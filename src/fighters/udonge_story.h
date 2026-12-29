#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/udonge.h"
#include "fighters/action_update.h"
#include "fighters/story_update.h"
#include "fighters/udonge_skills.h"

#include <cassert>

namespace udonge_update {

using namespace action_update;

__forceinline void MirrorShot(Udonge& fighter, float* args, float angle) {
    args[0] = angle;
    args[1] = 20;
    args[2] = 0;
    fighter.Spawn(900, fighter.position.x + Cos(-args[0]) * 100 * fighter.direction,
                  fighter.position.y + Sin(-args[0]) * 100 + 85,
                  fighter.direction, 1, args, 3);
}

__forceinline void MirrorPattern(Udonge& fighter) {
    fighter.CheckLedge();
    story::AdvanceStory(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.action_values[0] = 90;
        switch (g_Difficulty) {
        case 3: fighter.action_data[0] = 8; break;
        case 2: fighter.action_data[0] = 6; break;
        case 1: fighter.action_data[0] = 4; break;
        case 0: fighter.action_data[0] = 2; break;
        }
    }
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 12 == 0 && fighter.action_data[0] > 0) {
            float args[3];
            MirrorShot(fighter, args, fighter.action_values[0]);
            MirrorShot(fighter, args, -fighter.action_values[0]);
            fighter.PlayCharacterSound(5);
            --fighter.action_data[0];
            fighter.action_values[0] += 10;
        }
        if (!fighter.action_data[0]) {
            ++fighter.action_data[1];
            if (fighter.action_data[1] >= 90) {
                fighter.NextSequence();
            }
        }
    }
}

__forceinline void StoryPulse(Udonge& fighter, float* args, float step, float extent) {
    args[0] = step;
    args[1] = extent;
    args[2] = 0;
    fighter.Spawn(911, fighter.position.x - 8 * fighter.direction, fighter.position.y + 120,
                  fighter.direction, 1, args, 3);
}

__forceinline void PulsePattern(Udonge& fighter) {
    fighter.CheckLedge();
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(8);
        float args[3];
        switch (g_Difficulty) {
        case 3: StoryPulse(fighter, args, 3, 360); break;
        case 2: StoryPulse(fighter, args, 2.75f, 300); break;
        case 1: StoryPulse(fighter, args, 2.5f, 240); break;
        case 0: StoryPulse(fighter, args, 2.5f, 240); break;
        }
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 48) {
        fighter.NextSequence();
    }
}

__forceinline void ConePattern(Udonge& fighter) {
    fighter.CheckLedge();
    OpenCone(fighter, 0.25f);
    if (fighter.sequence == 1) {
        if (fighter.sequence_time % 30 == 0) {
            ConeEdges(fighter, 110, true, 912);
        }
        if (InsideCone(fighter)) {
            fighter.image_time = 3;
        }
        if (fighter.sequence_time >= 180) {
            fighter.NextSequence();
            fighter.action_data[0] = 0;
            return;
        }
    }
    if (fighter.action_data[0] == 1) {
        if (fighter.action_data[1] % 60 == 0) {
            fighter.PlayCharacterSound(13);
        }
        ++fighter.action_data[1];
    }
    if (EnteredSequence(fighter, 2)) {
        float args[3] = { static_cast<float>(RandomRange(360)), 0, 3 };
        fighter.Spawn(912, fighter.opponent->position.x, fighter.opponent->position.y + 100,
                      fighter.direction, 1, args, 3);
        fighter.PlayCharacterSound(14);
    }
    AdvanceOrIdle(fighter);
    if (!fighter.sequence && EnteredFrame(fighter, 8)) {
        fighter.action_data[0] = 1;
        ConeEdges(fighter, 110, false, 912);
        fighter.cone_angle = 0;
        switch (g_Difficulty) {
        case 3: fighter.action_values[0] = 1.5f; break;
        case 2: fighter.action_values[0] = 1.2f; break;
        case 1: fighter.action_values[0] = 0.8f; break;
        case 0: fighter.action_values[0] = 0.6f; break;
        }
    }
}

__forceinline void DecoyPattern(Udonge& fighter) {
    if (fighter.sequence == 1) {
        // The count below is the divisor for a random draw. Only four story
        // difficulties assign it. Avoid passing an unset count from an invalid setup.
#ifndef TH123_MATCH_RETAIL_LAYOUT
        if (g_Difficulty < 0 || g_Difficulty > 3) {
            return;
        }
#endif
        assert(g_Difficulty >= 0 && g_Difficulty <= 3);
        switch (g_Difficulty) {
        case 3: fighter.action_data[3] = 6; break;
        case 2: fighter.action_data[3] = 5; break;
        case 1: fighter.action_data[3] = 4; break;
        case 0: fighter.action_data[3] = 2; break;
        }
        if (EnteredSequence(fighter, 1)) {
            fighter.action_data[1] = static_cast<short>(RandomRange(fighter.action_data[3]));
        }
        if (fighter.action_data[0] >= fighter.action_data[3]) {
            if (fighter.opacity < 30) {
                fighter.NextSequence();
                return;
            }
            fighter.opacity -= 30;
        }
        if (fighter.sequence_time % 15 == 0 && fighter.action_data[0] < fighter.action_data[3]) {
            fighter.PlayCharacterSound(19);
            float args[4] = { -45.0f - RandomRange(40), RandomRange(5) + 20.0f, 1, 0 };
            if (fighter.action_data[1] == fighter.action_data[0]) {
                args[3] = 1;
            }
            if (fighter.action_data[0] % 2 == 0) {
                fighter.Spawn(920, fighter.position.x, fighter.position.y,
                              fighter.direction, 1, args, 4);
            } else {
                fighter.Spawn(920, fighter.position.x, fighter.position.y,
                              -fighter.direction, 1, args, 4);
            }
            ++fighter.action_data[0];
        }
    }
    AdvanceOrIdle(fighter);
}

__forceinline void Appear(Udonge& fighter, bool story_idle) {
    fighter.speed.x = 3;
    if (fighter.action_data[0] < 252) {
        fighter.action_data[0] += 3;
    } else {
        fighter.action_data[0] = 255;
    }
    fighter.opacity = fighter.action_data[0];
    if (story_idle ? fighter.position.x <= 800 : fighter.position.x >= 480) {
        fighter.position.x = story_idle ? 800.0f : 480.0f;
        fighter.opacity = 255;
        fighter.Stop();
        fighter.SetAction(story_idle ? Character::kStoryIdle : Character::kIdle);
        return;
    }
    if (story_idle) {
        story::AdvanceStory(fighter);
    } else {
        AdvanceOrIdle(fighter);
    }
}

} // namespace udonge_update
