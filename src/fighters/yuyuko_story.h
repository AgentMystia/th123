#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/yuyuko.h"
#include "fighters/action_update.h"
#include "fighters/story_update.h"

namespace yuyuko_update {

using namespace action_update;

__forceinline void StoryRush(Yuyuko& fighter) {
    if (fighter.speed.x > 12) {
        fighter.speed.x -= 0.5f;
        if (fighter.speed.x < 12) {
            fighter.speed.x = 12;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
        return;
    }
    if (!fighter.sequence && EnteredFrame(fighter, 3)) {
        fighter.speed.x = 15;
        DashBurst(fighter, 80, 80);
    }
    if (fighter.sequence == 1) {
        DashDust(fighter, false);
        if (fighter.sequence_time > 30) {
            fighter.NextSequence();
            return;
        }
    }
    if (fighter.sequence == 2) {
        BrakeForward(fighter, 0.5f);
    }
}

__forceinline void StoryBackDash(Yuyuko& fighter) {
    if (fighter.sequence == 2) {
        fighter.speed.x += 2;
        if (fighter.speed.x > 0) {
            fighter.speed.x = 0;
        }
    }
    if (!fighter.IsGrounded()) {
        DashDust(fighter, true);
        fighter.speed.y -= 0.5f;
        if (fighter.position.y + fighter.speed.y <= fighter.GroundHeight() && fighter.speed.y < 0) {
            fighter.speed.y = 0;
            fighter.position.y = fighter.GroundHeight();
            fighter.SetSequence(2);
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.speed.x = -14;
        fighter.speed.y = 4;
        BackDashBurst(fighter, 80);
    }
}

__forceinline void StoryLanding(Yuyuko& fighter) {
    fighter.PlayCommonSound(30);
    fighter.position.y = fighter.GroundHeight();
    fighter.speed.y = 0;
}

__forceinline void StoryRing(Yuyuko& fighter, float* args, float angle, bool sound_each) {
    if (!sound_each) {
        fighter.PlayCharacterSound(13);
    }
    for (int i = 0; i < 9; ++i) {
        if (sound_each) {
            fighter.PlayCharacterSound(13);
        }
        args[0] = i * 40 + angle;
        args[1] = 700;
        args[2] = 0;
        fighter.Spawn(900, fighter.position.x + (Cos(i * 60.0f) * 300 + 50) * fighter.direction,
                      fighter.position.y + 170 + Sin(i - 6.0f) * 300,
                      fighter.direction, 1, args, 3);
    }
}

__forceinline void StorySpiral(Yuyuko& fighter, float* args, int interval, int turn) {
    if (!fighter.sequence_time) {
        fighter.action_values[1] = static_cast<float>(RandomRange(360));
    }
    if (!(fighter.sequence_time % interval) && fighter.action_values[0] <= 100) {
        fighter.PlayCharacterSound(10);
        const double turn_angle = fighter.action_values[0] * turn;
        args[0] = static_cast<float>(turn_angle + fighter.action_values[1]);
        args[1] = 6;
        args[2] = 0;
        fighter.Spawn(901, fighter.position.x, fighter.position.y + 120,
                      fighter.direction, 1, args, 3);
        args[2] = 5;
        fighter.Spawn(901, fighter.position.x, fighter.position.y + 120,
                      fighter.direction, 1, args, 3);
        fighter.action_values[0] += 1;
    }
}

__forceinline void FadeStep(Yuyuko& fighter, bool right) {
    if (fighter.sequence == 1) {
        if (fighter.channels.alpha >= 6) {
            fighter.channels.alpha -= 6;
        } else {
            fighter.channels.alpha = 0;
        }
    }
    if (fighter.sequence == 3) {
        if (fighter.channels.alpha <= 249) {
            fighter.channels.alpha += 6;
        } else {
            fighter.channels.alpha = 255;
        }
    }
    story::AdvanceStory(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(55);
    }
    if (EnteredSequence(fighter, 3)) {
        if (right) {
            fighter.position.x += RandomRange(300) + 250.0f;
        } else {
            fighter.position.x -= RandomRange(300) + 250.0f;
        }
        fighter.PlayCharacterSound(55);
    }
}

__forceinline void StoryCard(Yuyuko& fighter) {
    fighter.position.x = 640;
    if (!fighter.sequence && fighter.frame <= 2 && !(fighter.sequence_time % 5)) {
        float args[3];
        args[0] = static_cast<float>(RandomRange(360));
        args[1] = RandomRange(250) + 50.0f;
        args[2] = 3;
        // Both axes use cosine, placing these particles along a diagonal.
        fighter.Spawn(922, fighter.position.x + Cos(-args[0]) * args[1] * fighter.direction,
                      fighter.position.y + 100 + Cos(-args[0]) * args[1], fighter.direction,
                      -1, args, 3);
    }
    if (fighter.sequence == 1 && fighter.sequence_time >= 120) {
        fighter.NextSequence();
        return;
    }
    if (fighter.sequence == 2) {
        fighter.position.y = Sin(fighter.sequence_time * 3.0f) *
            fighter.action_values[2] + fighter.action_values[1];
        fighter.action_values[2] += 0.1f;
        if (fighter.action_values[2] >= 60) {
            fighter.action_values[2] = 60;
        }
    }
    story::AdvanceStory(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.story_card_captured = true;
        fighter.ShowStoryCard(-1);
        fighter.SetSpellBackground(2, -1);
        fighter.RestoreHealth();
        fighter.counters[4] = 0;
        fighter.counters[story::kStep] = 1;
        fighter.counters[1] = 0;
        fighter.counters[story::kTimer] = 0;
        fighter.counters[0] = 0;
        fighter.PlayCommonSound(23);
        float args[3] = { 0, 0, 4 };
        fighter.Spawn(922, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
        args[2] = 0;
        fighter.Spawn(922, fighter.position.x, fighter.position.y,
                      fighter.direction, -1, args, 3);
        fighter.PlayCharacterSound(17);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 2)) {
        float args[3] = { 0, 0, 2 };
        fighter.Spawn(922, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, -1, args, 3);
        fighter.PlayCharacterSound(18);
    }
}

__forceinline void StoryEntrance(Yuyuko& fighter) {
    if (fighter.sequence <= 1) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(2);
            StoryLanding(fighter);
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kIdle);
    }
}

} // namespace yuyuko_update
