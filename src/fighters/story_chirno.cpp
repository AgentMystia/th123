#include "fighters/story_input.h"

#include "core/random.h"
#include "fighters/chirno.h"

using story::kStep;
using story::kTimer;

void Chirno::StoryInput() {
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
            counters[kStep] = static_cast<short>(RandomRange(3) + 1);
            counters[kTimer] = 600;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[kTimer] = 600;
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            story_jump_speed.x = -static_cast<float>(RandomRange(10)) - 10.0f;
            SetAction(715);
            counters[kStep] = 2;
            break;
        }
        if (counters[kStep] == 2) {
            if (opponent->hp > 0) {
                if (story::CanStart(*this)) {
                    SetAction(710);
                    counters[kStep] = 3;
                    break;
                }
            } else {
                counters[kStep] = 1;
            }
        }
        if (counters[kStep] == 3 && opponent->hp > 0 && story::CanStart(*this)) {
            if (position.x > 640) {
                direction = -1;
            } else {
                direction = 1;
            }
            story_jump_speed.x = RandomRange(8) + 5.0f;
            story_jump_speed.y = 12.5f;
            story_jump_gravity = 0.4f;
            SetAction(702);
            counters[kStep] = 2;
            break;
        }
        if (counters[kStep] == 4 && opponent->hp > 0 && story::CanStart(*this)) {
            SetAction(711);
            counters[kStep] = 3;
            break;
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
            break;
        }
        if (counters[kStep] == 1) {
            if (action == 725) {
                counters[kStep] = 2;
            }
            if (story::CanStart(*this)) {
                TurnKeepingSpeed();
                SetAction(725);
                counters[kStep] = 2;
                counters[kTimer] = 60;
                break;
            }
        }
        if (counters[kStep] == 2 && opponent->hp > 0 && action == 725 && counters[kTimer] <= 0) {
            SetAction(721);
            break;
        }
        break;
    case 8: case 9: case 10: case 11:
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            story_jump_speed.x = -static_cast<float>(RandomRange(10)) - 10.0f;
            story_jump_speed.y = 12;
            story_jump_gravity = 0.5f;
            SetAction(703);
            counters[kStep] = 2;
            break;
        }
        if (counters[kStep] == 2) {
            if (opponent->hp > 0) {
                if (story::CanStart(*this)) {
                    TurnKeepingSpeed();
                    if (RandomRange(100) < 50) {
                        SetAction(730);
                    } else {
                        SetAction(732);
                    }
                    counters[kStep] = 3;
                    break;
                }
            } else {
                counters[kStep] = 1;
            }
        }
        if (counters[kStep] == 3 && opponent->hp > 0 && story::CanStart(*this)) {
            if (position.x > 640) {
                direction = -1;
            } else {
                direction = 1;
            }
            story_jump_speed.x = RandomRange(5) + 5.0f;
            story_jump_speed.y = 12.5f;
            story_jump_gravity = 0.4f;
            SetAction(702);
            counters[kStep] = 2;
            break;
        }
        if (counters[kStep] == 4 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            if (RandomRange(100) < 50) {
                SetAction(730);
            } else {
                SetAction(732);
            }
            counters[kStep] = 3;
            break;
        }
        break;
    }
}
