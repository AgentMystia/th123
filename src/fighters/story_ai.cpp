#include "fighters/story_input.h"

#include "fighters/namazu.h"
#include "fighters/reimu.h"
#include "fighters/remilia.h"
#include "fighters/youmu.h"

#include "core/random.h"

#include <cstdlib>

using story::kStep;
using story::kTimer;

namespace {

__forceinline void Jump(Remilia& self, short next) {
    self.TurnKeepingSpeed();
    self.story_jump_speed.x = 15.0f - RandomRange(30);
    self.story_jump_speed.y = RandomRange(4) + 15.0f;
    self.story_jump_gravity = 0.75f;
    self.SetAction(701);
    self.counters[kStep] = next;
}

__forceinline void ReimuPattern(Reimu& actor, short action) {
    if (actor.flag_868 && actor.IsHit()) {
        actor.counters[kStep] = 1;
        actor.counters[kTimer] = 180;
    }
    if (!actor.counters[kStep] && !actor.flag_868 && story::CanStart(actor)) {
        actor.counters[kTimer] = 600;
        actor.SetAction(770);
        actor.counters[kStep] = 1;
    } else if (actor.counters[kStep] == 1 && story::CanStart(actor)) {
        actor.TurnKeepingSpeed();
        actor.SetAction(action);
        actor.counters[kStep] = 1;
        actor.counters[kTimer] = 60;
    }
}

} // namespace

void Namazu::CpuInput() {
    story::BeginDecision(*this);
    story::ClearInput(*this, false);
    if (action > kFirstHit - 1 && action < kFirstGuard) {
        story::ResetDecision(*this);
        // The first roll uses the remainder, unlike RandomRange.
        if (RandomU32() % 100 <= 10) {
            input.buttons[0] = 1;
            input.horizontal = RandomRange(3) - 1;
        }
    }
    story::ResetAttack(*this);
    counters[5] = static_cast<short>(RandomRange(1000));
}

void Youmu::StoryInput() {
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
        if (counters[kStep] == 0 && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            story::JumpFromIdle(*this);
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
        if (counters[kStep] == 0 && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1 && story::CanStart(*this)) {
            SetAction(720);
            counters[kStep] = 1;
        }
        break;
    case 8: case 9: case 10: case 11:
        if (counters[kStep] == 0 && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            story::JumpFromIdle(*this);
        } else if (counters[kStep] == 2) {
            if (opponent->hp <= 0) {
                counters[kStep] = 1;
            } else if (story::CanStart(*this)) {
                TurnKeepingSpeed();
                if (RandomRange(100) <= 50) {
                    SetAction(731);
                } else {
                    SetAction(730);
                }
                counters[kStep] = 1;
            }
        }
        break;
    case 12: case 13: case 14: case 15:
        if (counters[kStep] == 0 && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1 && story::CanStart(*this)) {
            counters[kStep] = 2;
            SetAction(740);
        }
        break;
    }
}

void Remilia::StoryInput() {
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
        if (counters[kStep] == 0 && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            Jump(*this, 2);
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
        if (counters[kStep] == 0 && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(720);
            counters[kStep] = 3;
        } else if (counters[kStep] == 2 && opponent->hp > 0 && story::CanStart(*this)) {
            Jump(*this, 3);
        } else if (counters[kStep] == 3 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(721);
            counters[kStep] = 1;
        }
        break;
    case 8: case 9: case 10: case 11:
        if (counters[kStep] == 0 && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1) {
            TurnKeepingSpeed();
            if (story::CanStart(*this)) {
                counters[kStep] = 1;
                if (RandomRange(100) <= 50) {
                    SetAction(731);
                } else {
                    SetAction(730);
                }
            }
        }
        break;
    case 12: case 13: case 14: case 15:
        if (counters[kStep] == 0 && story::CanStart(*this)) {
            SetAction(740);
            counters[kStep] = 1;
        }
        break;
    }
}

void Reimu::StoryInput() {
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
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            story::JumpTowardCenter(*this, 12);
            counters[kStep] = 2;
        } else if (counters[kStep] == 2) {
            if (opponent->hp <= 0) {
                counters[kStep] = 1;
            } else if (story::CanStart(*this)) {
                if (counters[5] >= 3) {
                    story_jump_speed.x = 2.0f - RandomRange(4);
                    story_jump_speed.y = 20;
                    story_jump_gravity = 0.5f;
                    counters[5] = 0;
                    TurnKeepingSpeed();
                    SetAction(711);
                } else {
                    ++counters[5];
                    TurnKeepingSpeed();
                    SetAction(710);
                }
                counters[kStep] = 1;
            }
        }
        break;
    case 4: case 5: case 6: case 7:
        ReimuPattern(*this, 720);
        break;
    case 8: case 9: case 10: case 11:
        ReimuPattern(*this, 730);
        break;
    case 12: case 13: case 14: case 15:
        if (flag_868 && IsHit()) {
            counters[kStep] = 1;
            counters[kTimer] = 180;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[kTimer] = 600;
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(740);
            counters[kTimer] = 480;
            counters[kStep] = 1;
        }
        break;
    }
}

namespace {

__forceinline void NamazuPattern(Namazu& actor, short start, short attack) {
    if (actor.flag_868 && actor.IsHit()) {
        actor.counters[kStep] = 1;
        actor.counters[kTimer] = 300;
    }
    if (!actor.counters[kStep] && story::CanStart(actor)) {
        actor.SetAction(start);
        actor.counters[kStep] = 1;
    } else if (actor.counters[kStep] == 1 && story::CanStart(actor)) {
        actor.SetAction(attack);
        actor.counters[kStep] = 1;
    }
}

__forceinline void SetJump(Namazu& actor, bool forward) {
    if (forward) {
        actor.story_jump_speed.x = RandomRange(3) + 2.0f;
    } else {
        actor.story_jump_speed.x = -2.0f - RandomRange(3);
    }
    actor.story_jump_speed.y = RandomRange(40) * 0.1f + 4.0f;
    actor.story_jump_gravity = 0.2f;
}

} // namespace

void Namazu::StoryInput() {
    story::BeginDecision(*this);
    // Distance is truncated to whole units before the absolute value.
    const float distance = std::abs(static_cast<int>(opponent->position.x - position.x));
    story::ClearInput(*this, true);
    if (action > kFirstHit - 1 && action < kFirstGuard) {
        story::ResetDecision(*this);
        if (hp <= 0) {
            flag_868 = false;
        }
    }
    story::ResetAttack(*this);
    if (cards < 1) {
        return;
    }

    switch (hand[0].id) {
    case 248: case 249: case 250: case 251:
    case 252: case 253: case 254: case 255:
        story::UseCpu(*this);
        break;
    case 0: case 1: case 2: case 3:
        NamazuPattern(*this, 770, 710);
        break;
    case 4: case 5: case 6: case 7:
        NamazuPattern(*this, 770, 720);
        break;
    case 8: case 9: case 10: case 11:
        if (flag_868 && IsHit()) {
            counters[kStep] = 1;
            counters[kTimer] = 300;
        }
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && story::CanStart(*this)) {
            if (distance > 400) {
                SetAction(730);
                counters[kStep] = 1;
            } else if (RandomRange(100) <= 50) {
                SetAction(730);
                counters[kStep] = 1;
            } else {
                SetAction(731);
                counters[kStep] = 1;
            }
        }
        break;
    case 12: case 13: case 14: case 15:
        if (flag_868 && IsHit()) {
            counters[kStep] = static_cast<short>(RandomRange(2) + 1);
            counters[kTimer] = 300;
        }
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && story::CanStart(*this)) {
            SetAction(740);
            counters[kStep] = 2;
        } else if (counters[kStep] == 2 && story::CanStart(*this) && opponent->hp > 0) {
            TurnKeepingSpeed();
            // Match the facing direction to the side of the stage. The center
            // belongs to the right side for this jump.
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
            SetAction(kJump);
        }
        break;
    case 16: case 17: case 18: case 19:
        NamazuPattern(*this, 771, 750);
        break;
    }
}
