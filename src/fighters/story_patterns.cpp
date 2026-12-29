#include "fighters/story_input.h"

#include "battle/environment.h"
#include "core/math.h"
#include "core/random.h"
#include "fighters/udonge.h"
#include "fighters/yuyuko.h"

#include <cassert>

using story::kStep;

namespace {

__forceinline void JumpFromEdge(Yuyuko& actor, bool forward) {
    if (forward) {
        actor.story_jump_speed.x = RandomRange(5) + 5.0f;
    } else {
        actor.story_jump_speed.x = -5.0f - RandomRange(5);
    }
    actor.story_jump_speed.y = RandomRange(4) + 12.0f;
    actor.story_jump_gravity = 0.3f;
    actor.SetAction(701);
    actor.counters[kStep] = 2;
}

__forceinline void RestartPattern(CharacterEx& actor, short action) {
    actor.SetAction(action);
    actor.counters[kStep] = 1;
}

__forceinline void ReleaseRing(Yuyuko& actor) {
    enum { kRingTimer, kSecondTimer, kRingCount };
    int& rings = actor.unknown_890[kRingCount];
    --actor.unknown_890[kRingTimer];
    --actor.unknown_890[kSecondTimer];
    if (actor.unknown_890[kRingTimer] > 0) {
        return;
    }

    // Both story selectors only supply 0..3. A replay must honor that
    // precondition too. The original switch has no fallback value.
    assert(g_Difficulty >= 0 && g_Difficulty <= 3);
    float limit;
    switch (g_Difficulty) {
    case 3:
        limit = 6;
        break;
    case 2:
        limit = 4;
        break;
    case 1:
        limit = 3;
        break;
    case 0:
        limit = 1;
        break;
    }
    if (actor.unknown_890[kRingTimer] % 30) {
        return;
    }
    if (limit > rings) {
        float x = RandomRange(800) + 240.0f;
        float y = RandomRange(400) + 100.0f;
        float parameters[3];
        parameters[1] = RandomRange(100) + 650.0f;
        for (float i = 0; i < 12; ++i) {
            parameters[0] = i * 30.0f;
            parameters[2] = 0;
            actor.Spawn(920, x, y, actor.direction, 1, parameters, 3);
        }
        ++rings;
        actor.PlayCharacterSound(13);
    } else {
        rings = 0;
        actor.unknown_890[kRingTimer] = 180;
    }
}

} // namespace

void Yuyuko::StoryInput() {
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
        if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            if (position.x < 320) {
                if (direction == 1) {
                    JumpFromEdge(*this, true);
                } else {
                    JumpFromEdge(*this, false);
                }
            } else if (position.x > 960) {
                if (direction == 1) {
                    JumpFromEdge(*this, false);
                } else {
                    JumpFromEdge(*this, true);
                }
            } else {
                story_jump_speed.x = 5.0f - RandomRange(10);
                story_jump_speed.y = RandomRange(4) + 10.0f;
                story_jump_gravity = 0.3f;
                SetAction(701);
                counters[kStep] = 2;
                break;
            }
        }
        if (counters[kStep] == 2) {
            if (opponent->hp <= 0) {
                counters[kStep] = 1;
            } else if (story::CanStart(*this)) {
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
        } else if (counters[kStep] == 1 && story::CanStart(*this)) {
            SetAction(720);
            counters[kStep] = 2;
        } else if (counters[kStep] == 2 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            if (position.x < 320) {
                if (direction == 1) {
                    RestartPattern(*this, 725);
                    break;
                } else {
                    RestartPattern(*this, 726);
                    break;
                }
            } else if (position.x > 960) {
                if (direction == 1) {
                    RestartPattern(*this, 726);
                    break;
                } else {
                    RestartPattern(*this, 725);
                    break;
                }
            } else {
                if (RandomRange(100) <= 50) {
                    RestartPattern(*this, 725);
                    break;
                } else {
                    RestartPattern(*this, 726);
                    break;
                }
            }
        }
        break;
    case 8: case 9: case 10: case 11:
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(730);
            counters[kStep] = 1;
        } else if (action == 731 && sequence == 2) {
            ReleaseRing(*this);
        }
        break;
    }
}

namespace {

__forceinline void SpawnAroundOpponent(Udonge& actor) {
    float angle = RandomRange(360);
    float radius = RandomRange(200) + 100.0f;
    float parameters[3];
    parameters[0] = RandomRange(360);
    parameters[1] = RandomRange(8) + 5.0f;
    parameters[2] = 4;
    actor.Spawn(910, Cos(angle) * radius + actor.opponent->position.x,
                Sin(angle) * radius + actor.opponent->position.y + 100.0f,
                actor.direction, 1, parameters, 3);
    actor.PlayCharacterSound(2);
}

__forceinline void TimedWalk(Udonge& actor, float speed) {
    if (speed > 0) {
        actor.SetAction(705);
        actor.story_walk_speed[0] = speed;
    } else {
        actor.SetAction(706);
        actor.story_walk_speed[1] = speed;
    }
    actor.counters[story::kTimer] = static_cast<short>(RandomRange(30) + 60);
}

} // namespace

void Udonge::StoryInput() {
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
            if (opponent->hp > 0) {
                if (story::CanStart(*this)) {
                    TurnKeepingSpeed();
                    SetAction(710);
                    counters[kStep] = 2;
                    break;
                }
            } else {
                counters[kStep] = 1;
            }
        }
        if (counters[kStep] == 2 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            story_jump_speed.x = RandomRange(15);
            story_jump_speed.y = RandomRange(4) + 8.0f;
            story_jump_gravity = 0.3f;
            SetAction(701);
            counters[kStep] = 1;
        }
        break;
    case 4: case 5: case 6: case 7:
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[4] = 0;
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] >= 1 && action != 770) {
            if (!(++counters[4] % 3)) {
                SpawnAroundOpponent(*this);
            }
        }
        if (counters[kStep] == 1) {
            if (!story::CanStart(*this)) {
                if ((action == 705 || action == 706) && counters[story::kTimer] <= 0) {
                    SetAction(kStoryIdle);
                    counters[kStep] = 3;
                    return;
                }
            } else {
                if (RandomRange(100) < 50) {
                    TurnKeepingSpeed();
                    story_jump_speed.x = RandomRange(5) + 5.0f;
                    story_jump_speed.y = RandomRange(4) + 12.0f;
                    story_jump_gravity = 0.3f;
                    SetAction(701);
                    counters[kStep] = 3;
                    break;
                }
                // The faster walk occurs on opposite sides of the edge test.
                if (direction == 1) {
                    if (position.x < 180) {
                        TimedWalk(*this, 6);
                        break;
                    } else if (RandomRange(100) > 50) {
                        TimedWalk(*this, 5);
                        break;
                    } else {
                        TimedWalk(*this, -5);
                        break;
                    }
                } else {
                    if (position.x > 1100) {
                        TimedWalk(*this, 5);
                        break;
                    } else if (RandomRange(100) > 50) {
                        TimedWalk(*this, 6);
                        break;
                    } else {
                        TimedWalk(*this, -6);
                        break;
                    }
                }
            }
        }
        if (counters[kStep] == 3) {
            if (opponent->hp <= 0) {
                counters[kStep] = 1;
            } else if (story::CanStart(*this)) {
                TurnKeepingSpeed();
                if (RandomRange(100) <= 60) {
                    RestartPattern(*this, 725);
                } else {
                    RestartPattern(*this, 726);
                }
            }
        }
        break;
    case 8: case 9: case 10: case 11:
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1) {
            if (opponent->hp > 0) {
                if (story::CanStart(*this)) {
                    TurnKeepingSpeed();
                    SetAction(730);
                    counters[kStep] = 2;
                    break;
                }
            } else {
                counters[kStep] = 1;
            }
        }
        if (counters[kStep] == 2 && opponent->hp > 0 && counters[story::kTimer] <= 0 &&
            story::CanStart(*this)) {
            TurnKeepingSpeed();
            story_jump_speed.x = RandomRange(5) + 10.0f;
            story_jump_speed.y = RandomRange(4) + 8.0f;
            story_jump_gravity = 0.5f;
            SetAction(702);
            counters[kStep] = 1;
        }
        break;
    }
}
