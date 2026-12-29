#include "fighters/story_input.h"

#include "core/random.h"
#include "fighters/meirin.h"

#include <cstdlib>

using story::kStep;
using story::kTimer;

namespace {

enum Step { kDecide = 1, kAfterJump, kFirst = 10, kSecond, kThird, kBack = 20, kForward };

__forceinline bool Roll(const Meirin& actor, Step attack, int threshold) {
    // A repeated action loses ten points, even if the first roll failed.
    return static_cast<float>(RandomRange(100)) <=
        threshold - (actor.counters[5] == attack) * 10;
}

__forceinline void Choose(Meirin& actor, Step attack) {
    actor.counters[kStep] = attack;
    actor.counters[5] = attack;
}

__forceinline bool TryAttack(Meirin& actor, Step step, short action) {
    if (actor.counters[kStep] == step) {
        if (actor.opponent->hp > 0) {
            if (story::CanStart(actor)) {
                actor.TurnKeepingSpeed();
                actor.SetAction(action);
                actor.counters[kStep] = kDecide;
                return true;
            }
        } else {
            actor.counters[kStep] = kDecide;
        }
    }
    return false;
}

__forceinline void Jump(Meirin& actor, bool forward) {
    actor.TurnKeepingSpeed();
    if (forward) {
        actor.story_jump_speed.x = RandomRange(5) + 10.0f;
    } else {
        actor.story_jump_speed.x = -static_cast<float>(RandomRange(5)) - 10.0f;
    }
    actor.story_jump_speed.y = RandomRange(15) * 0.1f + 5.0f;
    actor.story_jump_gravity = 0.5f;
    actor.SetAction(forward ? 707 : 708);
    actor.counters[kStep] = kAfterJump;
}

} // namespace

void Meirin::StoryInput() {
    movement_commands = 0;
    skill_commands = 0;
    const float distance = std::abs(static_cast<int>(opponent->position.x - position.x));
    --counters[kTimer];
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
        if (flag_868 && IsHit()) {
            counters[kStep] = kDecide;
            counters[kTimer] = 0;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[kTimer] = 600;
            SetAction(770);
            counters[kStep] = kDecide;
            break;
        }
        if (counters[kStep] == kDecide && opponent->hp > 0 && story::CanStart(*this)) {
            if (distance <= 300) {
                if (RandomRange(100) <= 25) {
                    counters[kStep] = kBack;
                } else if (Roll(*this, kFirst, 35)) {
                    Choose(*this, kFirst);
                } else if (Roll(*this, kThird, 35)) {
                    Choose(*this, kThird);
                } else {
                    Choose(*this, kSecond);
                }
                break;
            } else if (distance <= 600) {
                if (RandomRange(100) <= 10) {
                    counters[kStep] = kBack;
                } else if (RandomRange(100) <= 20.0f) {
                    counters[kStep] = kForward;
                    story_walk_speed[0] = RandomRange(10) + 20.0f;
                } else if (Roll(*this, kThird, 25)) {
                    Choose(*this, kThird);
                } else if (Roll(*this, kFirst, 25)) {
                    Choose(*this, kFirst);
                } else {
                    Choose(*this, kSecond);
                }
                break;
            } else {
                if (RandomRange(100) <= 40) {
                    counters[kStep] = kForward;
                    story_walk_speed[0] = RandomRange(20) + 40.0f;
                    break;
                } else if (Roll(*this, kFirst, 25)) {
                    Choose(*this, kFirst);
                    break;
                } else if (Roll(*this, kSecond, 25)) {
                    Choose(*this, kSecond);
                    break;
                }
                Choose(*this, kThird);
            }
        }
        if (counters[kStep] == kAfterJump && opponent->hp > 0 && story::CanStart(*this)) {
            if (distance <= 300) {
                if (Roll(*this, kFirst, 30)) {
                    Choose(*this, kFirst);
                } else if (Roll(*this, kThird, 40)) {
                    Choose(*this, kThird);
                } else {
                    Choose(*this, kSecond);
                }
                break;
            } else if (distance <= 600) {
                if (Roll(*this, kThird, 30)) {
                    Choose(*this, kThird);
                } else if (Roll(*this, kFirst, 30)) {
                    Choose(*this, kFirst);
                } else {
                    Choose(*this, kSecond);
                }
                break;
            } else if (distance >= 600) {
                if (Roll(*this, kFirst, 30)) {
                    Choose(*this, kFirst);
                    break;
                } else if (Roll(*this, kSecond, 25)) {
                    Choose(*this, kSecond);
                    break;
                }
                Choose(*this, kThird);
            }
        }
        if (TryAttack(*this, kFirst, 710) || TryAttack(*this, kSecond, 711) ||
            TryAttack(*this, kThird, 712)) {
            break;
        }
        if (counters[kStep] == kBack) {
            if (opponent->hp > 0) {
                if (story::CanStart(*this)) {
                    Jump(*this, false);
                    break;
                }
            } else {
                counters[kStep] = kDecide;
            }
        }
        if (counters[kStep] == kForward) {
            if (opponent->hp > 0) {
                if (story::CanStart(*this)) {
                    Jump(*this, true);
                    break;
                }
            } else {
                counters[kStep] = kDecide;
            }
        }
        break;
    case 4: case 5: case 6: case 7:
        if (flag_868 && IsHit()) {
            counters[kStep] = static_cast<short>(RandomRange(2) + 1);
            counters[kTimer] = 180;
        }
        if (!counters[kStep] && !flag_868 && story::CanStart(*this)) {
            counters[kTimer] = 600;
            SetAction(770);
            counters[kStep] = static_cast<short>(RandomRange(2) + 1);
        } else if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(720);
            counters[kTimer] = 60;
            counters[kStep] = 2;
        } else if (counters[kStep] == 2 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(721);
            counters[kStep] = 1;
            counters[kTimer] = 60;
        }
        break;
    }
}
