#pragma once

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/aya.h"
#include "fighters/aya_skills.h"
#include "fighters/story_update.h"

namespace aya_update {

using namespace action_update;

// The associated 900 object advances the dash in action_data[0].
__forceinline void StoryDash(Aya& fighter) {
    if (!fighter.sequence || fighter.sequence == 6) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 1 || fighter.sequence == 2) {
        if (fighter.action_data[0] == 1) {
            if (fighter.action_data[2] <= 60) {
                ++fighter.action_data[2];
            } else {
                fighter.position.y = fighter.opponent->position.y;
                fighter.direction = -fighter.direction;
                float args[3] = {0, 35, 0};
                fighter.Spawn(900, 640 - fighter.direction * 960, fighter.position.y,
                              fighter.direction, 1, args, 3);
                fighter.PlayCharacterSound(5);
                fighter.action_data[0] = 2;
            }
        }
        if (fighter.action_data[0] == 3) {
            fighter.speed.x = -60;
            if (fighter.WallDirection() == fighter.direction) {
                float args[3] = {0, 0, 5};
                fighter.Spawn(900, fighter.position.x - 300 * fighter.direction,
                              fighter.position.y + 150, fighter.direction, 1, args, 3);
                fighter.action_data[0] = 0;
                fighter.SetSequence(3);
                return;
            }
        }
    }
    if (fighter.sequence == 3 && fighter.action_data[0] == 1) {
        fighter.speed.x = 10;
        fighter.speed.y = -2;
        fighter.gravity.y = 0.45f;
        fighter.SetSequence(4);
        return;
    }
    if (fighter.sequence == 4 || fighter.sequence == 5) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(6);
            fighter.position.y = fighter.GroundHeight();
            fighter.Stop();
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
        return;
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.PlayCharacterSound(5);
        float args[3] = {0, 35, 0};
        fighter.Spawn(900, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
    }
    if (!fighter.sequence && EnteredFrame(fighter, 2)) {
        float args[3] = {0, 0, 5};
        fighter.Spawn(821, fighter.position.x, fighter.position.y, fighter.direction, -1, args, 3);
        args[2] = 6;
        fighter.Spawn(821, fighter.position.x, fighter.position.y, fighter.direction, -1, args, 3);
        LandingBurst(fighter, args, 60, 45, 480);
    }
}

__forceinline void TurnEntrance(Aya& fighter) {
    fighter.Advance();
    if (!fighter.sequence && EnteredFrame(fighter, 5)) {
        fighter.Spawn(990, fighter.position.x, fighter.position.y, fighter.direction, 1, 0, 0);
    }
    if (EnteredSequence(fighter, 1)) {
        fighter.direction = fighter.opponent->direction;
    }
    if (EnteredSequence(fighter, 2)) {
        float args[3] = {0, 0, 0};
        fighter.Spawn(997, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
        LandingBurst(fighter, args, 60);
        fighter.PlayCharacterSound(5);
    }
}

__forceinline void StoryEntrance(Aya& fighter, bool story_side) {
    if (fighter.IsLanding() && fighter.sequence < 2) {
        fighter.position.x = story_side ? 800.0f : 480.0f;
        fighter.ShakeCamera(5);
        float args[3] = {0, 0, 0};
        fighter.Spawn(821, fighter.position.x, fighter.position.y, fighter.direction, 1, args, 3);
        fighter.PlayCharacterSound(15);
        LandingBurst(fighter, args, 60);
        fighter.SetSequence(2);
        fighter.position.y = fighter.GroundHeight();
        fighter.Stop();
        return;
    }
    if (fighter.Advance()) {
        fighter.SetAction(story_side ? Character::kStoryIdle : Character::kIdle);
    }
}

__forceinline void SendRing(Aya& fighter, float* args, float count, float start) {
    float offset = static_cast<float>(RandomRange(360));
    if (count == 6) {
        for (float i = 0; i < count; ++i) {
            args[0] = i * 60 + offset;
            args[1] = 10;
            args[2] = 3;
            fighter.Spawn(901, fighter.position.x, fighter.position.y + 100,
                          fighter.direction, 1, args, 3);
        }
    }
    for (float i = 0; i < count; ++i) {
        args[0] = i * (360 / count) + offset;
        args[1] = 10;
        args[2] = 0;
        fighter.Spawn(901, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
    }
    for (float i = 0; i < count; ++i) {
        args[0] = i * (360 / count) + start + offset;
        args[1] = 6;
        args[2] = 0;
        fighter.Spawn(901, fighter.position.x, fighter.position.y + 100,
                      -fighter.direction, 1, args, 3);
    }
}

__forceinline void StoryRings(Aya& fighter, bool air) {
    if (!air || !fighter.sequence || fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    if (air && (fighter.sequence == 1 || fighter.sequence == 2)) {
        fighter.speed.y -= fighter.gravity.y;
        fighter.speed.x *= 0.98f;
        if (fighter.speed.y < 0) {
            fighter.speed.y = 0;
        }
    }
    if (air && fighter.sequence == 4) {
        fighter.speed.y -= fighter.gravity.y;
        if (fighter.IsLanding()) {
            fighter.SetSequence(5);
            fighter.Stop();
            fighter.position.y = fighter.GroundHeight();
            return;
        }
    }
    if (fighter.Advance()) {
        fighter.SetAction(Character::kStoryIdle);
        return;
    }
    if (air && EnteredSequence(fighter, 1)) {
        fighter.speed.y = 17.5f;
        fighter.speed.x = RandomRange(10) - 5.0f;
        fighter.gravity.y = 0.5f;
    }
    if (air && EnteredSequence(fighter, 3)) {
        fighter.Stop();
    }
    if (!air || fighter.sequence == 3) {
        if (EnteredFrame(fighter, 8)) {
            float args[3];
            switch (g_Difficulty) {
            case 3: SendRing(fighter, args, 6, 30); break;
            case 2: SendRing(fighter, args, 5, 36); break;
            case 1: SendRing(fighter, args, 4, 45); break;
            case 0: SendRing(fighter, args, 3, 60); break;
            }
            fighter.PlayCharacterSound(20);
        }
        if (air && EnteredFrame(fighter, 15)) {
            fighter.gravity.y = 0.5f;
        }
    }
}

__forceinline void StoryWind(Aya& fighter) {
    fighter.CheckLedge();
    if (fighter.sequence == 1 && fighter.sequence_time > 60) {
        fighter.NextSequence();
        return;
    }
    story::AdvanceStory(fighter);
    if (!fighter.sequence) {
        if (fighter.frame <= 4 && !(fighter.sequence_time % 3)) {
            fighter.action_values[0] -= 16;
            if (fighter.action_values[0] <= -180) {
                fighter.action_values[0] += 360;
            }
            float args[3] = {fighter.action_values[0], 15, 1};
            PlaceBurst(fighter, args);
        }
        if (EnteredFrame(fighter, 6)) {
            float args[3] = {0, 15, 0};
            fighter.Spawn(902, fighter.position.x + 80 * fighter.direction,
                          fighter.position.y, fighter.direction, 1, args, 3);
            fighter.PlayCharacterSound(10);
        }
    }
}

// A spread is measured across the full square centered on the nominal point.
// Keep both random arguments on Spawn to retain VC8's Y-before-X draw order.
__forceinline void StormEdge(Aya& fighter, float* args, float radius, int spread) {
    const AnimationObjectBase& origin = fighter;
    const double y = origin.position.y + 100 + Sin(180 - args[0]) * radius;
    const double x = origin.position.x + Cos(180 - args[0]) * radius * origin.direction;
    fighter.Spawn(903, x + static_cast<float>(RandomRange(spread)) - spread / 2,
                  y + static_cast<float>(RandomRange(spread)) - spread / 2,
                  fighter.direction, 1, args, 3);
}

__forceinline void StormArc(Aya& fighter, float* args, bool reverse, int spread) {
    if (reverse) {
        args[0] = fighter.action_values[1] + 180 + RandomRange(40) * 0.1f - 2;
    } else {
        args[0] = fighter.action_values[1] + RandomRange(40) * 0.1f - 2;
    }
    StormEdge(fighter, args, 1680, spread);
}

__forceinline void StormPair(Aya& fighter, float* args) {
    if (RandomRange(100) < 50) {
        StormArc(fighter, args, false, 300);
    } else {
        StormArc(fighter, args, true, 300);
    }
}

__forceinline void GatherStorm(Aya& fighter) {
    ++fighter.action_data[1];
    --fighter.action_data[2];
    if (fighter.action_data[2] <= 0) {
        fighter.action_data[4] -= 5;
        if (fighter.action_data[4] < 10) {
            fighter.action_data[4] = 10;
        }
        fighter.action_data[2] = fighter.action_data[4];
        float args[3];
        args[1] = 60.0f + RandomRange(30);
        if (args[1] >= 90) {
            args[1] = 90;
        }
        args[2] = 1;
        fighter.PlayCharacterSound(22);
        ++fighter.action_data[3];
        if (!(fighter.action_data[3] % 2)) {
            StormArc(fighter, args, false, 100);
        } else {
            StormArc(fighter, args, true, 100);
        }
        if (!(fighter.action_data[3] % 3)) {
            args[1] = 100.0f + fighter.action_data[4] * 2.0f;
            if (args[1] >= 100) {
                args[1] = 100;
            }
            args[2] = 2;
            StormPair(fighter, args);
        }
    }
    if (!fighter.action_data[0]) {
        fighter.speed.x = (640 - fighter.position.x) * 0.2f * fighter.direction;
        fighter.speed.y = (250 - fighter.position.y) * 0.2f;
    }
}

__forceinline void InnerArc(Aya& fighter, bool reverse) {
    fighter.PlayCharacterSound(0);
    float args[3];
    if (reverse) {
        args[0] = fighter.action_values[1] + 180 + RandomRange(30) - 15;
    } else {
        args[0] = fighter.action_values[1] + RandomRange(30) - 15;
    }
    args[1] = 30;
    args[2] = 9;
    StormEdge(fighter, args, 600, 100);
}

__forceinline void StormCycle(Aya& fighter, int interval) {
    if (!(fighter.action_data[1] % interval)) {
        InnerArc(fighter, false);
    }
    if (fighter.action_data[1] % interval == interval / 2) {
        InnerArc(fighter, true);
    }
}

__forceinline void FollowStorm(Aya& fighter) {
    if (!(fighter.action_data[1] % 60)) {
        fighter.owner->PlayCharacterSound(10);
    }
    ++fighter.action_data[1];
    --fighter.action_data[2];
    --fighter.action_data[3];
    fighter.action_values[0] = -Atan2(
        fighter.opponent->position.y - fighter.position.y,
        (fighter.opponent->position.x - fighter.position.x) * fighter.direction);
    fighter.action_values[1] += 1;
    switch (g_Difficulty) {
    case 3: fighter.SetVelocity(fighter.action_values[0], 1.5f); break;
    case 2: fighter.SetVelocity(fighter.action_values[0], 1); break;
    case 1:
    case 0: fighter.SetVelocity(fighter.action_values[0], 0.75f); break;
    }
    if (!(fighter.action_data[1] % 20)) {
        float args[3];
        args[0] = fighter.action_values[1] + RandomRange(40) * 0.1f - 2;
        args[1] = 60.0f + RandomRange(30);
        args[2] = 6;
        StormEdge(fighter, args, 1680, 100);
    }
    switch (g_Difficulty) {
    case 3: StormCycle(fighter, 180); break;
    case 2: StormCycle(fighter, 360); break;
    }
    if (fighter.action_data[2] <= 0) {
        fighter.action_data[2] = 10;
        fighter.PlayCharacterSound(22);
        float args[3];
        args[1] = 120.0f + RandomRange(30);
        args[2] = 3;
        StormPair(fighter, args);
    }
    if (!fighter.action_data[3]) {
        fighter.action_data[4] -= 10;
        if (fighter.action_data[4] < 5) {
            fighter.action_data[4] = 5;
        }
        fighter.action_data[3] = fighter.action_data[4];
        float args[3];
        args[1] = 100.0f + fighter.action_data[4] * 2.0f;
        if (args[1] >= 180) {
            args[1] = 180;
        }
        args[2] = 2;
        StormPair(fighter, args);
    }
}

__forceinline void StoryStorm(Aya& fighter) {
    if (!fighter.sequence || fighter.sequence == 5) {
        fighter.CheckLedge();
    }
    if (fighter.sequence == 1) {
        GatherStorm(fighter);
        if (fighter.action_data[4] == 10) {
            fighter.NextSequence();
            fighter.action_data[3] = 0;
            fighter.action_data[4] = 60;
            return;
        }
    }
    if (fighter.sequence == 2) {
        FollowStorm(fighter);
    }
    AdvanceOrIdle(fighter);
    if (EnteredSequence(fighter, 1)) {
        fighter.action_data[2] = 60;
        fighter.action_data[3] = 60;
        fighter.action_data[4] = 60;
        fighter.action_values[1] = 0;
        float args[3] = {0, 0, 0};
        fighter.Spawn(903, fighter.position.x, fighter.position.y,
                      fighter.direction, 1, args, 3);
        args[2] = 4;
        fighter.Spawn(903, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
        args[2] = 5;
        fighter.Spawn(903, fighter.position.x, fighter.position.y + 100,
                      fighter.direction, 1, args, 3);
        fighter.direction = -1;
        fighter.PlayCharacterSound(21);
    }
}

} // namespace aya_update
