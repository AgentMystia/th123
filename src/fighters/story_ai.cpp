#include "fighters/namazu.h"
#include "fighters/reimu.h"
#include "fighters/remilia.h"
#include "fighters/youmu.h"

#include "core/random.h"

#include <cstdlib>

namespace {

// These two counters carry the same meaning across the story patterns.
// The final short is reused as a cycle counter or a random roll.
enum { kTimer = 2, kStep = 3 };

__forceinline void BeginDecision(CharacterEx& fighter) {
    --fighter.counters[kTimer];
    fighter.movement_commands = 0;
    fighter.skill_commands = 0;
}

__forceinline void ClearInput(CharacterEx& fighter, bool clear_stick) {
    if (clear_stick) {
        fighter.input.horizontal = 0;
        fighter.input.vertical = 0;
    }
    // Each button has a separate hold count. The original clears them in order.
    fighter.input.buttons[0] = 0;
    fighter.input.buttons[1] = 0;
    fighter.input.buttons[2] = 0;
    fighter.input.buttons[3] = 0;
    fighter.input.buttons[4] = 0;
    fighter.input.buttons[5] = 0;
}

__forceinline void ResetDecision(CharacterEx& fighter) {
    fighter.counters[4] = 0;
    fighter.counters[kStep] = 0;
    fighter.counters[1] = 0;
    fighter.counters[kTimer] = 0;
    fighter.counters[0] = 0;
}

__forceinline void ResetAttack(CharacterEx& fighter) {
    if (fighter.action <= Character::kLastWakeup) {
        fighter.counters[4] = 0;
        fighter.counters[0] = 0;
    }
}

__forceinline void PrepareStoryInput(CharacterEx& fighter) {
    BeginDecision(fighter);
    ClearInput(fighter, true);
    if (fighter.action > Character::kFirstHit - 1 && fighter.action < Character::kFirstGuard) {
        ResetDecision(fighter);
    }
    ResetAttack(fighter);
}

__forceinline bool CanStart(const CharacterEx& fighter) {
    return fighter.action == Character::kStoryIdle || fighter.action == Character::kIdle;
}

__forceinline void UseCpu(CharacterEx& fighter) {
    if (fighter.action == Character::kStoryIdle) {
        fighter.SetAction(Character::kIdle);
    }
    fighter.CpuInput();
}

__forceinline void Jump(Youmu& self) {
    self.TurnKeepingSpeed();
    self.story_jump_speed.x = RandomRange(20);
    self.story_jump_speed.y = RandomRange(4) + 10.0f;
    self.story_jump_gravity = 0.5f;
    self.SetAction(701);
    self.counters[kStep] = 2;
}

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
    if (!actor.counters[kStep] && !actor.flag_868 && CanStart(actor)) {
        actor.counters[kTimer] = 600;
        actor.SetAction(770);
        actor.counters[kStep] = 1;
    } else if (actor.counters[kStep] == 1 && CanStart(actor)) {
        actor.TurnKeepingSpeed();
        actor.SetAction(action);
        actor.counters[kStep] = 1;
        actor.counters[kTimer] = 60;
    }
}

} // namespace

void Namazu::CpuInput() {
    BeginDecision(*this);
    ClearInput(*this, false);
    if (action > kFirstHit - 1 && action < kFirstGuard) {
        ResetDecision(*this);
        // The first roll uses the remainder, unlike RandomRange.
        if (RandomU32() % 100 <= 10) {
            input.buttons[0] = 1;
            input.horizontal = RandomRange(3) - 1;
        }
    }
    ResetAttack(*this);
    counters[5] = static_cast<short>(RandomRange(1000));
}

void Youmu::StoryInput() {
    PrepareStoryInput(*this);
    if (cards < 1) {
        return;
    }
    switch (hand[0].id) {
    case 248: case 249: case 250: case 251:
    case 252: case 253: case 254: case 255:
        UseCpu(*this);
        break;
    case 0: case 1: case 2: case 3:
        if (counters[kStep] == 0 && CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1 && opponent->hp > 0 && CanStart(*this)) {
            Jump(*this);
        } else if (counters[kStep] == 2) {
            if (opponent->hp <= 0) {
                counters[kStep] = 1;
            } else if (CanStart(*this)) {
                TurnKeepingSpeed();
                SetAction(710);
                counters[kStep] = 1;
            }
        }
        break;
    case 4: case 5: case 6: case 7:
        if (counters[kStep] == 0 && CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1 && CanStart(*this)) {
            SetAction(720);
            counters[kStep] = 1;
        }
        break;
    case 8: case 9: case 10: case 11:
        if (counters[kStep] == 0 && CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1 && opponent->hp > 0 && CanStart(*this)) {
            Jump(*this);
        } else if (counters[kStep] == 2) {
            if (opponent->hp <= 0) {
                counters[kStep] = 1;
            } else if (CanStart(*this)) {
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
        if (counters[kStep] == 0 && CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1 && CanStart(*this)) {
            counters[kStep] = 2;
            SetAction(740);
        }
        break;
    }
}

void Remilia::StoryInput() {
    PrepareStoryInput(*this);
    if (cards < 1) {
        return;
    }
    switch (hand[0].id) {
    case 248: case 249: case 250: case 251:
    case 252: case 253: case 254: case 255:
        UseCpu(*this);
        break;
    case 0: case 1: case 2: case 3:
        if (counters[kStep] == 0 && CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && opponent->hp > 0 && CanStart(*this)) {
            Jump(*this, 2);
        } else if (counters[kStep] == 2) {
            if (opponent->hp <= 0) {
                counters[kStep] = 1;
            } else if (CanStart(*this)) {
                TurnKeepingSpeed();
                SetAction(710);
                counters[kStep] = 1;
            }
        }
        break;
    case 4: case 5: case 6: case 7:
        if (counters[kStep] == 0 && CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(720);
            counters[kStep] = 3;
        } else if (counters[kStep] == 2 && opponent->hp > 0 && CanStart(*this)) {
            Jump(*this, 3);
        } else if (counters[kStep] == 3 && CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(721);
            counters[kStep] = 1;
        }
        break;
    case 8: case 9: case 10: case 11:
        if (counters[kStep] == 0 && CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1) {
            TurnKeepingSpeed();
            if (CanStart(*this)) {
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
        if (counters[kStep] == 0 && CanStart(*this)) {
            SetAction(740);
            counters[kStep] = 1;
        }
        break;
    }
}

void Reimu::StoryInput() {
    BeginDecision(*this);
    ClearInput(*this, true);
    if (action > kFirstHit - 1 && action < kFirstGuard) {
        ResetDecision(*this);
        if (hp <= 0) {
            flag_868 = false;
        }
    }
    ResetAttack(*this);
    if (cards < 1) {
        return;
    }

    switch (hand[0].id) {
    case 248: case 249: case 250: case 251:
    case 252: case 253: case 254: case 255:
        UseCpu(*this);
        break;
    case 0: case 1: case 2: case 3:
        if (flag_868 && IsHit()) {
            counters[kStep] = static_cast<short>(RandomRange(2) + 1);
            counters[kTimer] = 600;
        }
        if (!counters[kStep] && !flag_868 && CanStart(*this)) {
            counters[5] = 0;
            counters[kTimer] = 600;
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && opponent->hp > 0 && CanStart(*this)) {
            TurnKeepingSpeed();
            // Once past center, bias the jump back toward the other half.
            if (direction == 1) {
                if (position.x > 640) {
                    story_jump_speed.x = 2.0f - RandomRange(12);
                } else {
                    story_jump_speed.x = RandomRange(12) - 2.0f;
                }
            } else {
                if (position.x < 640) {
                    story_jump_speed.x = 2.0f - RandomRange(12);
                } else {
                    story_jump_speed.x = RandomRange(12) - 2.0f;
                }
            }
            story_jump_speed.y = RandomRange(6) + 10.0f;
            story_jump_gravity = RandomRange(15) * 0.01f + 0.35f;
            if (story_jump_speed.x >= 5) {
                SetAction(702);
            } else if (story_jump_speed.x <= -5) {
                SetAction(703);
            } else {
                SetAction(701);
            }
            counters[kStep] = 2;
        } else if (counters[kStep] == 2) {
            if (opponent->hp <= 0) {
                counters[kStep] = 1;
            } else if (CanStart(*this)) {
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
        if (!counters[kStep] && !flag_868 && CanStart(*this)) {
            counters[kTimer] = 600;
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && CanStart(*this)) {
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
    if (!actor.counters[kStep] && CanStart(actor)) {
        actor.SetAction(start);
        actor.counters[kStep] = 1;
    } else if (actor.counters[kStep] == 1 && CanStart(actor)) {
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
    BeginDecision(*this);
    // Distance is truncated to whole units before the absolute value.
    const float distance = std::abs(static_cast<int>(opponent->position.x - position.x));
    ClearInput(*this, true);
    if (action > kFirstHit - 1 && action < kFirstGuard) {
        ResetDecision(*this);
        if (hp <= 0) {
            flag_868 = false;
        }
    }
    ResetAttack(*this);
    if (cards < 1) {
        return;
    }

    switch (hand[0].id) {
    case 248: case 249: case 250: case 251:
    case 252: case 253: case 254: case 255:
        UseCpu(*this);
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
        if (!counters[kStep] && CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && CanStart(*this)) {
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
        if (!counters[kStep] && CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && CanStart(*this)) {
            SetAction(740);
            counters[kStep] = 2;
        } else if (counters[kStep] == 2 && CanStart(*this) && opponent->hp > 0) {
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
