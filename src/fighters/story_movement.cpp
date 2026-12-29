#include "fighters/story_input.h"

#include "battle/environment.h"
#include "core/random.h"
#include "fighters/sanae.h"
#include "fighters/utsuho.h"

using story::kStep;
using story::kTimer;

namespace {

__forceinline void SetDelay(Sanae& fighter) {
    switch (g_Difficulty) {
    case 3:
        fighter.counters[kTimer] = static_cast<short>(RandomRange(90) + 60);
        break;
    case 2:
        fighter.counters[kTimer] = static_cast<short>(RandomRange(120) + 60);
        break;
    case 1:
        fighter.counters[kTimer] = static_cast<short>(RandomRange(180) + 60);
        break;
    case 0:
        fighter.counters[kTimer] = static_cast<short>(RandomRange(240) + 60);
        break;
    }
}

__forceinline void SetJump(Sanae& fighter, bool forward) {
    if (forward) {
        fighter.story_jump_speed.x = RandomRange(8) + 3.0f;
    } else {
        fighter.story_jump_speed.x = -3.0f - RandomRange(8);
    }
    fighter.story_jump_speed.y = RandomRange(80) * 0.1f + 8.0f;
    fighter.story_jump_gravity = 0.5f;
}

} // namespace

void Sanae::StoryInput() {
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
        if (flag_868 && IsHit()) {
            counters[kStep] = 1;
            counters[kTimer] = 0;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[kTimer] = 0;
            SetAction(770);
            counters[kStep] = 3;
            break;
        }
        if (counters[kStep] == 1 && story::CanAttack(*this)) {
            SetDelay(*this);
            counters[kStep] = 3;
            SetAction(710);
            break;
        }
        if (counters[kStep] == 2) {
            // This draw occurs even on frames that can't start the next attack.
            counters[kTimer] = static_cast<short>(RandomRange(240) + 60);
            if (story::CanAttack(*this)) {
                SetDelay(*this);
                counters[kStep] = 3;
                SetAction(711);
                break;
            }
        }
        if (counters[kStep] == 3 && story::CanAttack(*this) && counters[kTimer] <= 0) {
            counters[kStep] = static_cast<short>(RandomRange(100) >= 50) + 1;
        }
        break;
    case 4: case 5: case 6: case 7:
        if (flag_868 && IsHit()) {
            counters[kStep] = static_cast<short>(RandomRange(100) > 50) + 1;
            counters[kTimer] = 0;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[kTimer] = 600;
            SetAction(770);
            counters[kStep] = static_cast<short>(RandomRange(100) > 50) + 1;
        } else if (counters[kStep] == 1 && story::CanAttack(*this)) {
            if (counters[kTimer] <= 0) {
                counters[kTimer] = static_cast<short>(RandomRange(180) + 600);
                counters[kStep] = 2;
                SetAction(721);
            } else {
                counters[kStep] = 2;
                SetAction(720);
            }
        } else if (counters[kStep] == 2 && story::CanAttack(*this)) {
            TurnKeepingSpeed();
            if (position.x < 640) {
                if (direction == 1) {
                    SetJump(*this, true);
                } else {
                    SetJump(*this, false);
                }
            } else {
                if (direction == -1) {
                    SetJump(*this, true);
                } else {
                    SetJump(*this, false);
                }
            }
            counters[kStep] = 1;
            SetAction(701);
        }
        break;
    }
}

void Utsuho::StoryInput() {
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
        if (flag_868 && IsHit()) {
            counters[kStep] = static_cast<short>(RandomRange(2) + 1);
            counters[kTimer] = 600;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[5] = 0;
            counters[kTimer] = 600;
            SetAction(770);
            counters[kStep] = 2;
        } else if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            story::JumpTowardCenter(*this, 16);
            counters[kStep] = 2;
        } else if (counters[kStep] == 2) {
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
        if (flag_868 && IsHit()) {
            counters[kStep] = 1;
            counters[kTimer] = 180;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[kTimer] = 600;
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(720);
            counters[kStep] = 1;
            counters[kTimer] = 60;
        }
        break;
    case 8: case 9: case 10: case 11:
        if (flag_868 && IsHit()) {
            counters[kStep] = static_cast<short>(RandomRange(2) + 1);
            counters[kTimer] = 180;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[kTimer] = 600;
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(731);
            counters[kStep] = 2;
            counters[kTimer] = 60;
        } else if (counters[kStep] == 2 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(732);
            counters[kStep] = 2;
            counters[kTimer] = 60;
        }
        break;
    case 12: case 13: case 14: case 15:
        if (flag_868 && IsHit()) {
            counters[kStep] = 1;
            counters[kTimer] = 180;
        }
        counters[kStep] = 1;
        if (opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(740);
            counters[kTimer] = 60;
        }
        break;
    }
}
