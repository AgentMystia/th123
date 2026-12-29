#include "fighters/story_input.h"

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/iku.h"

#include <cassert>
#include <cmath>

using story::kStep;

namespace {

__forceinline void SetFlight(Iku& actor, int next_step) {
    if (actor.position.x <= 640) {
        actor.story_jump_speed.x = static_cast<float>(RandomRange(8)) * actor.direction;
        actor.story_jump_speed.y = RandomRange(4) + 8.0f;
    } else {
        actor.story_jump_speed.x = -static_cast<float>(RandomRange(8)) * actor.direction;
        actor.story_jump_speed.y = RandomRange(4) + 8.0f;
    }
    actor.story_jump_gravity = 0.25f;
    actor.SetAction(701);
    actor.counters[kStep] = static_cast<short>(next_step);
}

__forceinline void FollowOpponent(Iku& actor) {
    actor.story_jump_speed.y = RandomRange(4) + 8.0f;
    actor.story_jump_gravity = 0.25f;
    actor.story_jump_speed.x = std::fabs(actor.opponent->position.x - actor.position.x) /
        (actor.story_jump_speed.y * 2 / actor.story_jump_gravity);
    // The subtraction is unsigned, so rolls below three hit the high cap.
    actor.story_jump_speed.x += RandomRange(6) - 3;
    if (actor.story_jump_speed.x >= 10) {
        actor.story_jump_speed.x = 10;
    }
    if (actor.story_jump_speed.x <= -10) {
        actor.story_jump_speed.x = -10;
    }
    actor.SetAction(701);
    actor.counters[kStep] = 2;
}

__forceinline void ReleaseRing(Iku& actor, float count, float start, bool alternate,
                               float* parameters) {
    // The loop counter is single precision. The comparison retains a wider bound.
    float i = 0;
    const double entries = count;
    for (; i < entries; ++i) {
        if (alternate) {
            parameters[0] = (360.0f / count) * i + start + 180.0f / count;
            parameters[1] = 6;
        } else {
            parameters[0] = (360.0f / count) * i + start;
            parameters[1] = 4;
        }
        parameters[2] = 0;
        actor.Spawn(930, actor.position.x, actor.position.y + 100, actor.direction, 1,
                    parameters, 3);
    }
}

__forceinline void UpdatePattern(Iku& actor) {
    enum { kTick, kNextObject, kAge };
    // The story menus supply exactly four difficulty levels.
    assert(g_Difficulty >= 0 && g_Difficulty <= 3);
    float parameters[3];
    float count;
    int interval;
    int ring_interval;
    switch (g_Difficulty) {
    case 3:
        count = 12;
        interval = 120;
        ring_interval = 240;
        break;
    case 2:
        count = 12;
        interval = 130;
        ring_interval = 300;
        break;
    case 1:
        count = 10;
        interval = 140;
        ring_interval = 300;
        break;
    case 0:
        count = 10;
        interval = 150;
        ring_interval = 300;
        break;
    }
    ++actor.unknown_890[kTick];
    if (!(actor.unknown_890[kTick] % ring_interval) && g_Difficulty != 0) {
        actor.PlayCharacterSound(0);
        float start = static_cast<float>(RandomRange(30));
        ReleaseRing(actor, count, start, false, parameters);
        if (g_Difficulty == 3) {
            ReleaseRing(actor, count, start, true, parameters);
        }
    }
    if (actor.unknown_890[kTick] % interval == 60) {
        parameters[0] = 0;
        parameters[1] = 0;
        parameters[2] = 4;
        actor.unknown_890[kNextObject] = 1;
        actor.unknown_890[kAge] = 0;
        actor.Spawn(930, actor.position.x, actor.position.y + 100, actor.direction, 1,
                    parameters, 3);
    }
    if (actor.unknown_890[kNextObject] > 0) {
        float limit;
        switch (g_Difficulty) {
        case 3:
            limit = 8;
            break;
        case 2:
            limit = 7;
            break;
        case 1:
            limit = 6;
            break;
        case 0:
            limit = 4;
            break;
        }
        if (!(actor.unknown_890[kAge] % 4)) {
            parameters[0] = static_cast<float>(RandomRange(360));
            parameters[1] = RandomRange(480) + 20.0f;
            parameters[2] = 2;
            // Both coordinates use the same cosine in the original.
            actor.Spawn(930,
                        Cos(-parameters[0]) * parameters[1] * actor.direction + actor.position.x,
                        Cos(-parameters[0]) * parameters[1] + actor.position.y + 100,
                        actor.direction, 1, parameters, 3);
            ++actor.unknown_890[kNextObject];
        }
        if (actor.unknown_890[kNextObject] - 1 > limit) {
            actor.unknown_890[kNextObject] = 0;
        }
        ++actor.unknown_890[kAge];
    }
}

} // namespace

void Iku::StoryInput() {
    story::PrepareStoryInput(*this);
    if (cards < 1) {
        return;
    }
    switch (hand[0].id) {
    case 248: case 249: case 250: case 251:
    case 252: case 253: case 254: case 255:
        story::UseCpu(*this);
        break;
    case 0: case 1: case 2: case 3:
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(710);
            counters[kStep] = 2;
        } else if (counters[kStep] == 2 && story::CanStart(*this)) {
            SetFlight(*this, 1);
        }
        break;
    case 4: case 5: case 6: case 7:
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            counters[4] = static_cast<short>(RandomRange(3));
            if (g_Difficulty == 0 || g_Difficulty == 1) {
                counters[4] = 0;
            }
            if (!counters[4]) {
                story_jump_speed.x = 2.0f - RandomRange(8);
                story_jump_speed.y = RandomRange(4) + 8.0f;
                story_jump_gravity = 0.25f;
                SetAction(701);
                counters[kStep] = 2;
                break;
            } else if (counters[4] == 1) {
                FollowOpponent(*this);
                break;
            } else if (counters[4] == 2) {
                SetFlight(*this, 2);
                break;
            }
        }
        if (counters[kStep] == 2 && story::CanStart(*this)) {
            SetAction(720);
            counters[kStep] = 1;
        }
        break;
    case 8: case 9: case 10: case 11:
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && story::CanStart(*this)) {
            SetAction(730);
        }
        break;
    case 12: case 13: case 14: case 15:
        if (!counters[kStep]) {
            if (!story::CanStart(*this)) {
                strike_immunity = 2;
                projectile_immunity = 2;
            } else {
                counters[kStep] = 1;
                SetAction(740);
                break;
            }
        }
        if (counters[kStep] == 1) {
            UpdatePattern(*this);
        }
        break;
    }
}
