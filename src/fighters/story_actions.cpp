#include "fighters/story_input.h"

#include "battle/environment.h"
#include "core/random.h"
#include "fighters/komachi.h"
#include "fighters/sakuya.h"

using story::kStep;
using story::kTimer;

namespace {

__forceinline void Walk(CharacterEx& fighter, bool forward, float speed,
                        unsigned int range, short minimum) {
    if (forward) {
        fighter.SetAction(705);
        fighter.story_walk_speed[0] = speed;
    } else {
        fighter.SetAction(706);
        fighter.story_walk_speed[1] = -speed;
    }
    fighter.counters[kTimer] = static_cast<short>(RandomRange(range) + minimum);
}

enum WalkChoice { kLeaveEdge, kAdvance, kRetreat };
enum { kLeftEdge = 180, kRightEdge = 1100 };

__forceinline void ChooseWalk(Sakuya& fighter, WalkChoice choice) {
    Walk(fighter, choice != kRetreat, 6, 60, choice == kLeaveEdge ? 60 : 90);
}

__forceinline void ChooseWalk(Komachi& fighter, WalkChoice choice) {
    if (choice == kLeaveEdge) {
        Walk(fighter, true, 5, 30, 60);
    } else {
        Walk(fighter, choice != kRetreat, 4, 60, 30);
    }
}

__forceinline void SetJump(Sakuya& fighter) {
    fighter.story_jump_speed.x = RandomRange(6) - 3.0f;
    fighter.story_jump_speed.y = RandomRange(3) + 12.0f;
    fighter.story_jump_gravity = 0.5f;
}

__forceinline void SetDelay(Sakuya& fighter, short next) {
    switch (g_Difficulty) {
    case 3:
        fighter.counters[kTimer] = 10;
        break;
    case 2:
        fighter.counters[kTimer] = 15;
        break;
    case 1:
        fighter.counters[kTimer] = 20;
        break;
    case 0:
        fighter.counters[kTimer] = 30;
        break;
    }
    fighter.counters[kStep] = next;
}

__forceinline void EndDelay(Sakuya& fighter, short stage) {
    if (fighter.counters[kStep] == stage && fighter.counters[kTimer] <= 0 &&
        story::CanStart(fighter)) {
        fighter.SetAction(722);
        fighter.TurnKeepingSpeed();
        fighter.counters[kStep] = 1;
    }
}

__forceinline void SakuyaPattern(Sakuya& fighter, short attack) {
    if (!fighter.counters[kStep] && story::CanStart(fighter)) {
        fighter.SetAction(770);
        fighter.counters[kStep] = 1;
        return;
    }
    if (fighter.counters[kStep] == 1 && story::CanStart(fighter)) {
        fighter.SetAction(attack);
        fighter.counters[kStep] = 2;
        fighter.TurnKeepingSpeed();
        return;
    }
    if (fighter.counters[kStep] == 2 && story::CanStart(fighter)) {
        SetDelay(fighter, 3);
    }
    EndDelay(fighter, 3);
}

} // namespace

// Keep each walking choice as a separate exit. VC8 combines the two
// edge cases but keeps the test for each direction at its original site.
void Sakuya::StoryInput() {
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
            if (RandomRange(100) <= 50) {
                SetAction(710);
                counters[kStep] = 2;
            } else {
                SetAction(711);
                SetJump(*this);
                counters[kStep] = 2;
            }
            break;
        }
        if (counters[kStep] == 2 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            if (direction == 1) {
                if (position.x < kLeftEdge) {
                    ChooseWalk(*this, kLeaveEdge);
                    break;
                } else if (RandomRange(100) > 50) {
                    ChooseWalk(*this, kAdvance);
                    break;
                } else {
                    ChooseWalk(*this, kRetreat);
                    break;
                }
            } else {
                if (position.x > kRightEdge) {
                    ChooseWalk(*this, kLeaveEdge);
                    break;
                } else if (RandomRange(100) > 50) {
                    ChooseWalk(*this, kAdvance);
                    break;
                } else {
                    ChooseWalk(*this, kRetreat);
                    break;
                }
            }
        }
        if (action == 705 || action == 706) {
            if (direction == 1 && position.x > 1220 && speed.x > 0) {
                direction = -1;
            }
            if (direction == -1 && position.x < 60.0 && speed.x > 0) {
                direction = 1;
            }
            if (counters[kTimer] <= 0) {
                counters[kStep] = 1;
                SetAction(kStoryIdle);
            }
        }
        break;
    case 4: case 5: case 6: case 7:
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
            break;
        }
        if (counters[kStep] == 1 && story::CanStart(*this)) {
            SetAction(720);
            counters[kStep] = 2;
            TurnKeepingSpeed();
            break;
        }
        if (counters[kStep] == 2 && story::CanStart(*this)) {
            SetAction(721);
            SetJump(*this);
            counters[kStep] = 3;
            TurnKeepingSpeed();
            break;
        }
        if (counters[kStep] == 3 && story::CanStart(*this)) {
            SetDelay(*this, 4);
        }
        EndDelay(*this, 4);
        break;
    case 8: case 9: case 10: case 11:
        SakuyaPattern(*this, 730);
        break;
    case 12: case 13: case 14: case 15:
        SakuyaPattern(*this, 740);
        break;
    }
}

namespace {

__forceinline void EndWalk(Komachi& actor) {
    if ((actor.action == 705 || actor.action == 706) && actor.counters[kTimer] <= 0) {
        actor.counters[kStep] = 1;
        actor.SetAction(Character::kStoryIdle);
    }
}

__forceinline void ResumeWalk(Komachi& actor, bool at_edge) {
    if (at_edge) {
        ChooseWalk(actor, kLeaveEdge);
    } else if (RandomRange(100) > 50) {
        ChooseWalk(actor, kAdvance);
    } else {
        ChooseWalk(actor, kRetreat);
    }
}

} // namespace

void Komachi::StoryInput() {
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
        } else if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            SetAction(710);
            counters[kStep] = 2;
        } else if (counters[kStep] == 2 && opponent->hp > 0 && story::CanStart(*this)) {
            SetAction(711);
            counters[kStep] = 3;
        } else if (counters[kStep] == 3) {
            if (opponent->hp > 0 && story::CanStart(*this)) {
                TurnKeepingSpeed();
                if (direction == 1) {
                    if (position.x < kLeftEdge) {
                        ChooseWalk(*this, kLeaveEdge);
                        break;
                    } else if (RandomRange(100) > 50) {
                        ChooseWalk(*this, kAdvance);
                        break;
                    } else {
                        ChooseWalk(*this, kRetreat);
                        break;
                    }
                } else {
                    if (position.x > kRightEdge) {
                        ChooseWalk(*this, kLeaveEdge);
                        break;
                    } else if (RandomRange(100) > 50) {
                        ChooseWalk(*this, kAdvance);
                        break;
                    } else {
                        ChooseWalk(*this, kRetreat);
                        break;
                    }
                }
            }
            EndWalk(*this);
        }
        break;
    case 4: case 5: case 6: case 7:
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            story_jump_speed.x = 10.0f - RandomRange(20);
            story_jump_speed.y = RandomRange(4) + 10.0f;
            story_jump_gravity = 0.5f;
            SetAction(701);
            counters[kStep] = 2;
        } else if (counters[kStep] == 2 && opponent->hp > 0 && story::CanStart(*this)) {
            TurnKeepingSpeed();
            SetAction(720);
            counters[kStep] = 1;
        }
        break;
    case 8: case 9: case 10: case 11:
        if (!counters[kStep] && story::CanStart(*this)) {
            SetAction(770);
            counters[kStep] = 1;
        } else if (counters[kStep] == 1 && opponent->hp > 0 && story::CanStart(*this)) {
            SetAction(730);
            counters[kStep] = 2;
        } else if (counters[kStep] == 2) {
            if (opponent->hp > 0 && story::CanStart(*this)) {
                TurnKeepingSpeed();
                if (RandomRange(100) < 50) {
                    counters[kStep] = 1;
                    SetAction(732);
                } else {
                    if (direction == 1) {
                        ResumeWalk(*this, position.x < kLeftEdge);
                    } else {
                        ResumeWalk(*this, position.x > kRightEdge);
                    }
                    break;
                }
            }
            EndWalk(*this);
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
