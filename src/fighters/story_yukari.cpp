#include "fighters/story_walk.h"

#include "battle/environment.h"
#include "core/random.h"
#include "fighters/yukari.h"

#include <cassert>

using story::kStep;
using story::kTimer;

namespace {

__forceinline void Scatter(Yukari& actor) {
    if (actor.owner->hp <= 0) {
        actor.scatter_timer = 0;
    }
    // Only the four story difficulties are valid. As with the ring
    // count below, replay input must be checked before starting a match.
    assert(g_Difficulty >= 0 && g_Difficulty <= 3);
    int interval;
    switch (g_Difficulty) {
    case 3:
        interval = 6;
        break;
    case 2:
        interval = 8;
        break;
    case 1:
        interval = 9;
        break;
    case 0:
        interval = 10;
        break;
    }
    if (!(actor.scatter_timer % interval)) {
        float parameters[3] = {0, 0, 0};
        actor.Spawn(920, actor.position.x + (100.0f - RandomRange(300)) * actor.direction,
                    actor.position.y + 300.0f - RandomRange(400), actor.direction, -1,
                    parameters, 3);
    }
    --actor.scatter_timer;
}

__forceinline void JumpForward(Yukari& actor, float gravity) {
    actor.story_jump_speed.y = RandomRange(4) + 8.0f;
    actor.story_jump_gravity = gravity;
    actor.story_jump_speed.x = RandomRange(3) + 6.0f;
    actor.SetAction(702);
    actor.counters[kStep] = 1;
}

__forceinline void JumpBackward(Yukari& actor, float gravity) {
    actor.story_jump_speed.x = -static_cast<float>(RandomRange(3)) - 6.0f;
    actor.story_jump_speed.y = RandomRange(4) + 8.0f;
    actor.story_jump_gravity = gravity;
    actor.SetAction(703);
    actor.counters[kStep] = 1;
}

__forceinline void JumpFromEdge(Yukari& actor, float gravity, char direction) {
    actor.direction = direction;
    actor.story_jump_speed.x = RandomRange(3) + 6.0f;
    actor.story_jump_speed.y = RandomRange(4) + 8.0f;
    actor.story_jump_gravity = gravity;
    // Action initialization sees step 1 and may change it again.
    actor.counters[kStep] = 1;
    actor.SetAction(702);
}

__forceinline bool FacingEdge(const Yukari& actor) {
    return (actor.position.x >= 640 && actor.direction == 1) ||
           (actor.position.x <= 640 && actor.direction == -1);
}

__forceinline void MarkOpponent(Yukari& actor) {
    if (actor.target_timer <= 0) {
        switch (g_Difficulty) {
        case 3:
            actor.target_timer = 60;
            break;
        case 2:
            actor.target_timer = 65;
            break;
        case 1:
        case 0:
            actor.target_timer = 70;
            break;
        }
        float parameters[3] = {0, 0, 0};
        actor.Spawn(930, actor.opponent->position.x, actor.opponent->position.y + 100,
                    actor.direction, 1, parameters, 3);
    }
    --actor.target_timer;
}

// The first object is 100 units above the fighter. Each later pair
// is 75 units farther from that height in opposite directions.
__forceinline void SpreadFromEdge(Yukari& actor) {
    if (!(actor.edge_timer % 10)) {
        actor.PlayCharacterSound(22);
        float parameters[3] = {0, 40, 1};
        if (!actor.edge_step) {
            actor.Spawn(930, 1280.0f * (actor.direction == -1), actor.position.y + 100,
                        actor.direction, 1, parameters, 3);
        } else {
            actor.Spawn(930, 1280.0f * (actor.direction == -1),
                        actor.position.y + 100 + 75.0f * actor.edge_step,
                        actor.direction, 1, parameters, 3);
            actor.Spawn(930, 1280.0f * (actor.direction == -1),
                        actor.position.y + 100 - 75.0f * actor.edge_step,
                        actor.direction, 1, parameters, 3);
        }
        ++actor.edge_step;
    }
    --actor.edge_timer;
}

__forceinline void ReleaseRing(Yukari& actor) {
    assert(g_Difficulty >= 0 && g_Difficulty <= 3);
    // Keeping the two six-entry cases separate also preserves the
    // compiler's allocation of the count and loop index.
    float count;
    switch (g_Difficulty) {
    case 3:
        count = 10;
        break;
    case 2:
        count = 8;
        break;
    case 1:
        count = 6;
        break;
    case 0:
        count = 6;
        break;
    }
    float parameters[3];
    float start = static_cast<float>(RandomRange(360));
    float i = 0;
    const double entries = count;
    for (; i < entries; ++i) {
        parameters[0] = (360.0f / count) * i + start;
        parameters[1] = 360.0f / count;
        parameters[2] = 1;
        actor.Spawn(940, actor.position.x, actor.position.y + 100, actor.direction, 1,
                    parameters, 3);
    }
    // The last object retains the angle and spacing of the final ring entry.
    parameters[2] = 5;
    actor.Spawn(940, actor.position.x, actor.position.y + 100, actor.direction, 1, parameters, 3);
    actor.PlayCharacterSound(53);
}

__forceinline void SelectJump(Yukari& actor, float gravity) {
    actor.counters[4] = static_cast<short>(RandomRange(3));
    if (!actor.counters[4]) {
        if (FacingEdge(actor)) {
            JumpBackward(actor, gravity);
        } else {
            JumpForward(actor, gravity);
        }
    } else if (actor.counters[4] == 1) {
        JumpForward(actor, gravity);
    } else if (actor.counters[4] == 2) {
        if (actor.position.x <= 640) {
            JumpFromEdge(actor, gravity, 1);
        } else {
            JumpFromEdge(actor, gravity, -1);
        }
        actor.counters[kStep] = 1;
    }
}

} // namespace

void Yukari::StoryInput() {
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
            break;
        }
        if (counters[kStep] == 1) {
            if (opponent->hp <= 0) {
                counters[kStep] = 1;
                break;
            }
            if (story::CanStart(*this)) {
                TurnKeepingSpeed();
                SetAction(710);
                counters[kStep] = 1;
            }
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
            SetAction(720);
            counters[kStep] = 2;
        } else if (counters[kStep] == 2 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(721);
            counters[kStep] = 1;
        }
        break;
    case 8: case 9: case 10: case 11:
        if (counters[kStep] >= 1 && --scatter_delay <= 0 &&
            (action == kStoryIdle || action == 705 || action == 706 ||
             (action >= 701 && action <= 703 && sequence > 0) || action == 704)) {
            TurnKeepingSpeed();
            SetAction(730);
            break;
        }
        if (scatter_timer > 0) {
            Scatter(*this);
        }
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1) {
            if (opponent->hp > 0 && story::CanStart(*this)) {
                TurnKeepingSpeed();
                if (direction == 1) {
                    if (position.x < 180) {
                        story::Walk(*this, true, 5, 30, 30);
                        break;
                    } else if (RandomRange(100) > 50) {
                        story::Walk(*this, true, 4, 30, 30);
                        break;
                    } else {
                        story::Walk(*this, false, 4, 30, 30);
                        break;
                    }
                } else {
                    if (position.x > 1100) {
                        story::Walk(*this, true, 5, 30, 30);
                        break;
                    } else if (RandomRange(100) > 50) {
                        story::Walk(*this, true, 4, 30, 30);
                        break;
                    } else {
                        story::Walk(*this, false, 4, 30, 30);
                        break;
                    }
                }
            }
            if ((action == 705 || action == 706) && counters[kTimer] <= 0) {
                counters[kStep] = 2;
                SetAction(kStoryIdle);
                break;
            }
        }
        if (counters[kStep] == 2 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SelectJump(*this, 0.2f);
        }
        break;
    case 12: case 13: case 14: case 15:
        if (hp <= max_hp * 0.33f) {
            MarkOpponent(*this);
        }
        if (edge_timer > 0) {
            SpreadFromEdge(*this);
        }
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            if (hp <= max_hp * 0.33f) {
                ++counters[5];
                counters[kStep] = 2;
                SetAction(741);
            } else if (!(counters[5] % 2)) {
                ++counters[5];
                counters[kStep] = 2;
                SetAction(740);
            } else {
                ++counters[5];
                counters[kStep] = 2;
                SetAction(741);
            }
            break;
        }
        if (counters[kStep] == 2 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SelectJump(*this, 0.3f);
        }
        break;
    case 16: case 17: case 18: case 19:
        if (action == 750 && sequence == 2) {
            if (!(ring_tick % 300)) {
                ReleaseRing(*this);
            }
            ++ring_tick;
        }
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(771);
            counters[kStep] = 1;
        }
        break;
    }
}
