#include "fighters/story_input.h"

#include "battle/environment.h"
#include "core/random.h"
#include "fighters/tenshi.h"

#include <cassert>

using story::kStep;
using story::kTimer;

namespace {

__forceinline void DropObject(Tenshi& actor) {
    assert(g_Difficulty >= 0 && g_Difficulty <= 3);
    int interval;
    switch (g_Difficulty) {
    case 3:
        interval = 50;
        break;
    case 2:
        interval = 60;
        break;
    case 1:
        interval = 80;
        break;
    case 0:
        interval = 120;
        break;
    }
    if (!(actor.unknown_920[2] % interval)) {
        float parameters[3];
        parameters[0] = RandomRange(40) + 70.0f;
        parameters[1] = 6;
        parameters[2] = 9;
        actor.Spawn(920, RandomRange(1000) + 120.0f, 900, actor.direction, 1, parameters, 3);
    }
    if (actor.action == Character::kIdle || actor.action == Character::kStoryIdle) {
        actor.SetAction(731);
    } else {
        ++actor.unknown_920[2];
    }
}

__forceinline void StartPhase(Tenshi& actor, short phase) {
    actor.action_values[4] = 2;
    float parameters[3] = {0, 0, 18};
    actor.counters[kStep] = 1;
    actor.action_data[3] = phase;
    actor.strike_immunity = 180;
    actor.projectile_immunity = 180;
    actor.counters[kTimer] = 180;
    actor.Spawn(940, 30 * actor.direction + actor.position.x, actor.position.y + 120,
                actor.direction, 1, parameters, 3);
}

__forceinline void ReturnToIdle(Tenshi& actor) {
    actor.action_data[1] = 0;
    actor.action_data[4] = 0;
    actor.counters[kStep] = 6;
    actor.counters[kTimer] = 60;
}

__forceinline void AdvancePhase(Tenshi& actor) {
    if (actor.action == 750 && actor.sequence == 1) {
        // Damage during a single update can cross more than one threshold.
        if (actor.action_data[3] == 1 && actor.hp <= 7500) {
            StartPhase(actor, 2);
        }
        if (actor.action_data[3] == 2 && actor.hp <= 5000) {
            StartPhase(actor, 3);
        }
        if (actor.action_data[3] == 3 && actor.hp <= 2500) {
            StartPhase(actor, 4);
        }
    }
    if (!actor.counters[kStep]) {
        actor.action_data[4] = 0;
        actor.counters[kTimer] = 240;
    }
    if (actor.counters[kStep] == 1) {
        actor.action_data[4] = 1;
        if (actor.hp >= 7500) {
            if (actor.counters[kTimer] <= 0) {
                actor.counters[kTimer] = 120;
                actor.counters[kStep] = 2;
                actor.action_data[1] = 0;
                actor.action_data[4] = 2;
            }
        } else if (actor.hp >= 5000) {
            if (actor.counters[kTimer] <= 0) {
                if (!actor.counters[4]) {
                    actor.counters[kStep] = 2;
                    actor.action_data[4] = 2;
                    actor.counters[kTimer] = 120;
                    actor.counters[4] = 1;
                    actor.action_data[1] = 0;
                    return;
                } else if (actor.counters[4] == 1) {
                    actor.counters[kStep] = 3;
                    actor.counters[4] = 0;
                    actor.action_data[4] = 3;
                    actor.action_data[1] = 0;
                    actor.counters[kTimer] = 60;
                    return;
                }
            }
        } else if (actor.hp >= 2500) {
            if (actor.counters[kTimer] <= 0) {
                if (!actor.counters[5]) {
                    actor.counters[kTimer] = 180;
                    actor.counters[kStep] = 4;
                    actor.counters[5] = 1;
                    actor.counters[4] = 1;
                    actor.action_data[1] = 0;
                    return;
                }
                if (!(actor.counters[4] % 3)) {
                    actor.counters[kTimer] = 180;
                    actor.counters[kStep] = 4;
                    ++actor.counters[4];
                    actor.action_data[1] = 0;
                    return;
                }
                if (RandomRange(100) < 50) {
                    ++actor.counters[4];
                    actor.counters[kTimer] = 240;
                    actor.action_data[1] = 0;
                    actor.counters[kStep] = 2;
                    actor.action_data[4] = 2;
                } else {
                    ++actor.counters[4];
                    actor.counters[kTimer] = 240;
                    actor.action_data[1] = 0;
                    actor.counters[kStep] = 3;
                    actor.action_data[4] = 3;
                }
                return;
            }
        } else if (actor.counters[kTimer] <= 0) {
            actor.action_data[1] = 0;
            actor.counters[kTimer] = 60;
            if (!g_Difficulty) {
                actor.counters[kTimer] = 120;
            }
            actor.counters[kStep] = 7;
            actor.action_data[4] = 4;
            return;
        }
    }
    if (actor.counters[kStep] == 2) {
        actor.action_data[4] = 2;
        if (actor.counters[kTimer] <= 0) {
            ReturnToIdle(actor);
            return;
        }
    }
    if (actor.counters[kStep] == 3) {
        actor.action_data[4] = 3;
        if (actor.counters[kTimer] <= 0) {
            ReturnToIdle(actor);
            return;
        }
    }
    if (actor.counters[kStep] == 4) {
        actor.action_data[4] = 4;
        if (actor.counters[kTimer] <= 0) {
            actor.action_data[1] = 0;
            actor.action_data[4] = 5;
            actor.counters[kTimer] = 180;
            actor.counters[kStep] = 5;
            return;
        }
    }
    if (actor.counters[kStep] == 5) {
        actor.action_data[4] = 5;
        if (actor.counters[kTimer] <= 0) {
            ReturnToIdle(actor);
            return;
        }
    }
    if (actor.counters[kStep] == 6) {
        actor.action_data[4] = 0;
        if (actor.counters[kTimer] <= 0) {
            actor.action_data[1] = 0;
            actor.action_data[4] = 1;
            actor.counters[kStep] = 1;
            actor.counters[kTimer] = 120;
            return;
        }
    }
    if (actor.counters[kStep] == 7) {
        actor.action_data[4] = 4;
        if (actor.counters[kTimer] <= 0) {
            actor.action_data[1] = 0;
            actor.action_data[4] = 6;
            actor.counters[kStep] = 8;
            actor.counters[kTimer] = 60;
            return;
        }
    }
    if (actor.counters[kStep] == 8) {
        actor.action_data[4] = 5;
        if (actor.counters[kTimer] <= 0) {
            actor.action_data[1] = 0;
            actor.action_data[4] = 0;
            actor.counters[kStep] = 1;
            actor.counters[kTimer] = 30;
        }
    }
}

} // namespace

void Tenshi::StoryInput() {
    story::PrepareStoryInput(*this);
    if (opponent->hp <= 0) {
        return;
    }
    if (action >= kFirstHit && action <= kLastWakeup) {
        counters[kStep] = 0;
        counters[4] = 0;
    }
    if (cards < 1) {
        return;
    }
    switch (hand[0].id) {
    case 248: case 249: case 250: case 251:
    case 252: case 253: case 254: case 255:
        story::UseCpu(*this);
        break;
    case 0: case 1: case 2: case 3:
        if (!counters[kStep] && action == kStoryIdle) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (opponent->hp <= 0) {
            break;
        }
        if (counters[kStep] == 1 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            counters[kStep] = 2;
            SetAction(710);
        } else if (counters[kStep] == 2 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            if (position.x <= 640) {
                story_jump_speed.x = static_cast<float>(RandomRange(12)) * direction;
                story_jump_speed.y = RandomRange(4) + 12.0f;
            } else {
                story_jump_speed.x = -static_cast<float>(RandomRange(12)) * direction;
                story_jump_speed.y = RandomRange(4) + 12.0f;
            }
            story_jump_gravity = 0.35f;
            SetAction(701);
            counters[kStep] = 1;
        }
        break;
    case 4: case 5: case 6: case 7:
        if (!counters[kStep] && action == kStoryIdle) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (opponent->hp > 0 && counters[kStep] == 1 &&
            (action == kIdle || action == kStoryIdle)) {
            SetAction(720);
        }
        break;
    case 8: case 9: case 10: case 11:
        if (!counters[kStep] && action == kStoryIdle) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (opponent->hp > 0 && counters[kStep] == 1) {
            DropObject(*this);
        }
        break;
    case 12: case 13: case 14: case 15:
        if (!counters[kStep] && action == kStoryIdle) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (opponent->hp <= 0) {
            break;
        }
        if (counters[kStep] == 1 && story::CanStart(*this)) {
            counters[kStep] = 2;
            SetAction(740);
        } else if (counters[kStep] == 2 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            story_jump_speed.x = RandomRange(8) + 5.0f;
            story_jump_speed.y = RandomRange(4) + 12.0f;
            story_jump_gravity = 0.5f;
            SetAction(701);
            counters[kStep] = 1;
        }
        break;
    case 16: case 17: case 18: case 19:
        if (!story::CanStart(*this)) {
            AdvancePhase(*this);
            break;
        }
        SetAction(771);
        break;
    }
}
