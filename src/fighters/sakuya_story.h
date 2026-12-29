#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/action_update.h"
#include "fighters/sakuya.h"
#include "fighters/sakuya_spells.h"
#include "fighters/story_update.h"

namespace sakuya_update {

using namespace action_update;

__forceinline void StoryRing(Sakuya& fighter, int count, int interval, int speed) {
    for (float i = 0; i < count; i += 1.0f) {
        float shot[4];
        shot[0] = i * interval;
        shot[1] = static_cast<float>(speed);
        shot[2] = 0;
        RevolvingKnife(fighter, 900, shot, 3, 100);
    }
}

__forceinline void StoryBurst(Sakuya& fighter) {
    fighter.PlayCharacterSound(15);
    switch (g_Difficulty) {
    case 3:
        StoryRing(fighter, 30, 12, 8);
        StoryRing(fighter, 10, 12, 6);
        break;
    case 2:
        StoryRing(fighter, 30, 12, 8);
        break;
    case 1:
        StoryRing(fighter, 20, 18, 8);
        break;
    case 0:
        StoryRing(fighter, 15, 24, 6);
        break;
    }
}

__forceinline void StoryFan(Sakuya& fighter, float (&shot)[3], int count) {
    if (fighter.action_values[1] < count) {
        fighter.action_values[2] = -Atan2(fighter.opponent->position.y - fighter.position.y,
                                        (fighter.opponent->position.x - fighter.position.x) *
                                        fighter.direction);
        for (float i = 0; i < 3; ++i) {
            const double angle = i * 15.0;
            shot[0] = static_cast<float>(fighter.action_values[2] - 15 + angle);
            shot[1] = 15 - fighter.action_values[1];
            shot[2] = 7;
            RevolvingKnife(fighter, 901, shot, 3, 100);
        }
        ++fighter.action_values[1];
    }
}

__forceinline void StoryJump(Sakuya& fighter) {
    if (fighter.sequence == 4 && fighter.sequence_time > 90) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence > 0) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.sequence < 5 && fighter.speed.y < 0) {
            fighter.speed.y = 0;
            fighter.speed.x = 0;
        }
        if (fighter.IsLanding()) {
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            fighter.SetAction(709);
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(704);
        fighter.gravity.y = 0.25f;
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = fighter.story_jump_speed.x;
        fighter.speed.y = fighter.story_jump_speed.y;
        fighter.gravity.y = fighter.story_jump_gravity;
    }
    if (fighter.sequence == 3 && EnteredFrame(fighter, 7)) {
        fighter.gravity.y = 0;
        StoryBurst(fighter);
    }
    if (fighter.sequence == 5 && EnteredFrame(fighter, 1)) {
        fighter.gravity.y = 0.25f;
    }
}

__forceinline void StoryClockRing(Sakuya& fighter, float (&shot)[3],
                                    float& angle, int count, int step) {
    shot[1] = 15;
    shot[2] = 0;
    angle = static_cast<float>(RandomRange(360));
    for (float i = 0; i < count; i += 1.0f) {
        shot[0] = angle + i * step;
        fighter.Spawn(901, fighter.position.x, fighter.position.y + 130, 1, -1, shot, 3);
    }
}

__forceinline void StoryFreeze(Sakuya& fighter) {
    fighter.PlayCharacterSound(53);
    fighter.freeze_time = 60;
    fighter.opponent->render_mode = kGrayscale;
    float shot[3];
    shot[0] = 0;
    shot[1] = 0;
    shot[2] = 0;
    fighter.Spawn(854, 640, 480, 1, -2, shot, 3);
}

__forceinline void StoryColumn(Sakuya& fighter, float (&shot)[3], int count, int x, int y) {
    for (float i = 0; i < count; i += 1.0f) {
        shot[1] = RandomRange(30) * 0.1f + 3;
        fighter.Spawn(920, fighter.position.x + RandomRange(200) - x,
                      i * 30 + (fighter.position.y + y) + RandomRange(20) - 10, fighter.direction,
                      1, shot, 3);
    }
}

__forceinline void FrozenKnife(Sakuya& fighter, float* shot, int radius) {
    fighter.Spawn(930,
                  fighter.opponent->position.x + Cos(180 - shot[0]) * radius * fighter.direction,
                  fighter.opponent->position.y + Sin(180 - shot[0]) * radius + 100,
                  fighter.direction, 1, shot, 3);
}

} // namespace sakuya_update
