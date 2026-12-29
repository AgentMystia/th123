#include "fighters/story_input.h"

#include "core/random.h"
#include "fighters/marisa.h"

#include <cmath>

using story::kStep;
using story::kTimer;

namespace {

__forceinline bool StartRandomStep(Marisa& actor) {
    if (actor.flag_868 && actor.IsHit()) {
        actor.counters[kStep] = static_cast<short>(RandomRange(100) > 50) + 1;
        actor.counters[kTimer] = 0;
    }
    if (!actor.counters[kStep] && !actor.flag_868 && story::CanStart(actor)) {
        actor.counters[kTimer] = 600;
        actor.SetAction(770);
        actor.counters[kStep] = static_cast<short>(RandomRange(100) > 50) + 1;
        return true;
    }
    return false;
}

__forceinline void SetJump(Marisa& actor, bool forward, bool low) {
    if (forward) {
        actor.story_jump_speed.x = low ? RandomRange(3) + 3.0f : RandomRange(8) + 8.0f;
    } else {
        actor.story_jump_speed.x = low ? -3.0f - RandomRange(3) : -8.0f - RandomRange(8);
    }
    actor.story_jump_speed.y = RandomRange(50) * 0.1f + (low ? 5.0f : 10.0f);
    actor.story_jump_gravity = low ? 0.25f : 0.75f;
}

__forceinline void ReturnToCenter(Marisa& actor, bool low) {
    actor.TurnKeepingSpeed();
    if (actor.position.x < 640) {
        if (actor.direction == 1) {
            SetJump(actor, true, low);
        } else {
            SetJump(actor, false, low);
        }
    } else {
        if (actor.direction == -1) {
            SetJump(actor, true, low);
        } else {
            SetJump(actor, false, low);
        }
    }
    actor.counters[kStep] = 1;
    actor.SetAction(701);
}

} // namespace

void Marisa::StoryInput() {
    story::PrepareStoryInput(*this, true);
    if (cards < 1) {
        return;
    }
    switch (hand[0].id) {
    case 248: case 249: case 250: case 251:
    case 252: case 253: case 254: case 255:
        story::UseCpu(*this);
        break;
    case 0: case 1: case 2: case 3:
        if (StartRandomStep(*this)) {
            break;
        }
        if (counters[kStep] == 1 && story::CanAttack(*this)) {
            if (counters[kTimer] <= 0) {
                counters[kTimer] = static_cast<short>(RandomRange(180) + 600);
            }
            counters[kStep] = 2;
            SetAction(710);
            break;
        }
        if (counters[kStep] == 2 && story::CanAttack(*this)) {
            ReturnToCenter(*this, false);
        }
        break;
    case 4: case 5: case 6: case 7:
        if (StartRandomStep(*this)) {
            break;
        }
        if (counters[kStep] == 1 && story::CanAttack(*this) && counters[kTimer] <= 0) {
            counters[kTimer] = static_cast<short>(RandomRange(180) + 240);
            counters[kStep] = 2;
            // Near the opponent the first roll can bypass the second one.
            if (std::fabs(position.x - opponent->position.x) <= 300 && RandomRange(100) <= 50) {
                TurnKeepingSpeed();
                SetAction(721);
            } else if (RandomRange(100) > 30) {
                TurnKeepingSpeed();
                SetAction(720);
            } else {
                TurnKeepingSpeed();
                SetAction(721);
            }
        } else if (counters[kStep] == 2 && story::CanAttack(*this)) {
            ReturnToCenter(*this, true);
        }
        break;
    case 8: case 9: case 10: case 11:
        if (StartRandomStep(*this)) {
            break;
        }
        if (counters[kStep] == 1 && story::CanAttack(*this) && counters[kTimer] <= 0) {
            counters[kTimer] = static_cast<short>(RandomRange(180) + 240);
            counters[kStep] = 2;
            TurnKeepingSpeed();
            SetAction(730);
        } else if (counters[kStep] == 2 && story::CanAttack(*this)) {
            ReturnToCenter(*this, false);
        }
        break;
    }
}
