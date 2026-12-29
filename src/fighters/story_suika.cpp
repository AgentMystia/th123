#include "fighters/story_input.h"

#include "core/random.h"
#include "fighters/suika.h"

#include <cstdlib>

using story::kStep;
using story::kTimer;

namespace {

__forceinline void EdgeJump(Suika& actor, bool forward, float speed, float height, short next) {
    if (forward) {
        actor.story_jump_speed.x = RandomRange(5) + speed;
    } else {
        actor.story_jump_speed.x = -speed - RandomRange(5);
    }
    actor.story_jump_speed.y = RandomRange(4) + height;
    actor.story_jump_gravity = 0.5f;
    actor.SetAction(701);
    actor.counters[kStep] = next;
}

__forceinline void MiddleJump(Suika& actor, int range, float speed, float height, short next) {
    actor.story_jump_speed.x = speed - RandomRange(range);
    actor.story_jump_speed.y = RandomRange(4) + height;
    actor.story_jump_gravity = 0.5f;
    actor.SetAction(701);
    actor.counters[kStep] = next;
}

__forceinline void ReturnJump(Suika& actor, int range, float speed, float height,
                              float center_speed, float center_height) {
    actor.TurnKeepingSpeed();
    if (actor.position.x < 320) {
        if (actor.direction == 1) {
            EdgeJump(actor, true, speed, height, 1);
        } else {
            EdgeJump(actor, false, speed, height, 1);
        }
    } else if (actor.position.x > 960) {
        if (actor.direction == 1) {
            EdgeJump(actor, false, speed, height, 1);
        } else {
            EdgeJump(actor, true, speed, height, 1);
        }
    } else {
        MiddleJump(actor, range, center_speed, center_height, 1);
    }
}

__forceinline void Wait(Suika& actor) {
    actor.SetSequence(2);
    actor.counters[kStep] = 3;
    actor.counters[kTimer] = static_cast<short>(RandomRange(60) + 60);
}

__forceinline void ResetContact(Suika& actor) {
    actor.SetSequence(3);
    actor.collision = AttackObject::kNoContact;
    actor.collision_limit = 1;
    actor.counters[kStep] = 4;
}

} // namespace

void Suika::StoryInput() {
    story::PrepareStoryInput(*this);
    if (action >= kFirstHit && action <= kFirstGuard - 1 && channels.alpha != 255) {
        channels.alpha = 255;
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
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(710);
            counters[kStep] = 2;
            break;
        }
        if (counters[kStep] == 2 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            if (position.x < 320) {
                if (direction == 1) {
                    EdgeJump(*this, true, 5, 8, 3);
                } else {
                    EdgeJump(*this, false, 5, 8, 3);
                }
            } else if (position.x > 960) {
                if (direction == 1) {
                    EdgeJump(*this, false, 5, 8, 3);
                } else {
                    EdgeJump(*this, true, 5, 8, 3);
                }
            } else {
                MiddleJump(*this, 10, 5, 8, 3);
                break;
            }
        }
        if (counters[kStep] == 3 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(711);
            counters[kStep] = 4;
            break;
        }
        if (counters[kStep] == 4 && opponent->hp > 0 && story::CanStart(*this)) {
            ReturnJump(*this, 10, 5, 12, 5, 10);
        }
        break;
    case 4: case 5: case 6: case 7:
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(720);
            counters[kStep] = 2;
        } else if (counters[kStep] == 2 && opponent->hp > 0 && story::CanStart(*this)) {
            ReturnJump(*this, 20, 10, 10, 10, 12);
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
            SetAction(730);
            counters[kStep] = 2;
            break;
        }
        if (counters[kStep] == 2 && opponent->hp > 0 && action == 730 && sequence == 1 &&
            counters[kTimer] <= 0) {
            TurnKeepingSpeed();
            if (RandomRange(100) < 50) {
                Wait(*this);
            } else {
                ResetContact(*this);
            }
            break;
        }
        if (counters[kStep] == 3 && counters[kTimer] <= 0 && sequence == 2) {
            TurnKeepingSpeed();
            SetSequence(1);
            speed.x = 0;
            counters[kStep] = 5;
            if (RandomRange(100) <= 20) {
                ResetContact(*this);
            }
            break;
        }
        if (counters[kStep] == 4 && action == 730 && sequence == 1) {
            counters[kStep] = 5;
            if (RandomRange(100) < 20) {
                Wait(*this);
                break;
            }
        }
        if (counters[kStep] == 5) {
            TurnKeepingSpeed();
            // The comparison occurs before abs. This is a signed distance test.
            if (opponent->position.y >= 200 &&
                std::abs(position.x - opponent->position.x <= 350) && RandomRange(100) <= 80) {
                counters[kStep] = 2;
                SetSequence(9);
                Stop();
                break;
            } else {
                counters[kStep] = 2;
                SetSequence(7);
                Stop();
                break;
            }
        }
        break;
    case 12: case 13: case 14: case 15:
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && story::CanStart(*this)) {
            counters[kStep] = 1;
            SetAction(740);
        }
        break;
    case 16: case 17: case 18: case 19:
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1 && story::CanStart(*this)) {
            counters[kStep] = 2;
            SetAction(750);
        } else if (counters[kStep] == 2 && opponent->hp > 0 && story::CanStart(*this)) {
            ReturnJump(*this, 12, 3, 10, 6, 12);
        }
        break;
    }
}
