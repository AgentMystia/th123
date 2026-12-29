#include "fighters/story_input.h"

#include "core/random.h"
#include "fighters/aya.h"

using story::kStep;

namespace {

__forceinline void FastJump(Aya& actor) {
    actor.story_jump_speed.y = RandomRange(4) + 8.0f;
    actor.story_jump_gravity = 0.5f;
    actor.story_jump_speed.x = RandomRange(8) + 10.0f;
    actor.SetAction(702);
}

__forceinline void JumpAcross(Aya& actor, char facing) {
    actor.direction = facing;
    actor.story_jump_speed.x = RandomRange(12) + 8.0f;
    actor.story_jump_speed.y = RandomRange(4) + 8.0f;
    actor.story_jump_gravity = 0.5f;
    actor.SetAction(702);
}

} // namespace

void Aya::StoryInput() {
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
            story::JumpFromIdle(*this, true);
        } else if (counters[kStep] == 2) {
            if (opponent->hp <= 0) {
                counters[kStep] = 1;
            } else if (story::CanStart(*this)) {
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
        if ((counters[kStep] != 1 && counters[kStep] != 3) || !story::CanStart(*this)) {
            if (counters[kStep] == 2 && story::CanStart(*this)) {
                SetAction(720);
                counters[kStep] = 1;
            }
            break;
        }
        TurnKeepingSpeed();
        if (RandomRange(100) <= 50 && counters[kStep] == 1) {
            SetAction(721);
            counters[kStep] = 3;
        } else {
            story_jump_speed.x = (opponent->position.x - position.x) / 80.0f * direction;
            story_jump_speed.y = 16;
            story_jump_gravity = 0.4f;
            SetAction(701);
            counters[kStep] = 2;
        }
        break;
    case 8: case 9: case 10: case 11:
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            counters[kStep] = 2;
            SetAction(730);
        } else if (counters[kStep] == 2 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            counters[4] = static_cast<short>(RandomRange(3));
            if (!counters[4]) {
                if ((position.x >= 640 && direction == 1) ||
                    (position.x <= 640 && direction == -1)) {
                    story_jump_speed.x = -static_cast<float>(RandomRange(8)) - 10.0f;
                    story_jump_speed.y = RandomRange(4) + 8.0f;
                    story_jump_gravity = 0.5f;
                    SetAction(703);
                    counters[kStep] = 1;
                } else {
                    FastJump(*this);
                    counters[kStep] = 1;
                }
            } else if (counters[4] == 1) {
                FastJump(*this);
                counters[kStep] = 1;
            } else if (counters[4] == 2) {
                if (position.x <= 640) {
                    JumpAcross(*this, 1);
                } else {
                    JumpAcross(*this, -1);
                }
                counters[kStep] = 1;
            }
        }
        break;
    case 12: case 13: case 14: case 15:
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && story::CanStart(*this)) {
            counters[kStep] = 2;
            SetAction(740);
        }
        break;
    case 16: case 17: case 18: case 19:
        if (action != 750) {
            skill_commands = 750;
        }
        break;
    }
}
