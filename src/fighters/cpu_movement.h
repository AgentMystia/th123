#pragma once

#include "battle/character.h"
#include "core/random.h"

namespace cpu {

// Indices into CharacterEx::counters, shared with the story controls.
enum Decision {
    kAttack = 0,
    kMovement,
    kTimer,
    kStep,
    kChoice,
    kRoll
};

// Movement IDs 101 and 102 belong only to the six opponents that
// support dash shots. Their dispatch is in cpu_marisa.cpp.
enum Movement {
    kIdle,
    kWalkRight,
    kWalkLeft,
    kJumpAhead,
    kJumpUp,
    kJumpRight,
    kHighJumpAhead,
    kHighJumpUp,
    kHighJumpAway,
    kDashAhead,
    kDashAway,
    kFlyUpForward,
    kFlyUp,
    kFlyUpBack,
    kFlyForward,
    kFlyBack,
    kFlyDownForward,
    kFlyDown,
    kFlyDownBack,
    kRunningAttack = 100,
    kRunningB,
    kRunningC
};

__forceinline bool BackToCorner(const CharacterEx& actor) {
    return (actor.direction == 1 && actor.position.x < 240) ||
           (actor.direction == -1 && actor.position.x > 1040);
}

__forceinline bool RoomBehind(const CharacterEx& actor) {
    return (actor.direction == 1 && actor.position.x >= 240) ||
           (actor.direction == -1 && actor.position.x <= 1040);
}

__forceinline void Delay(CharacterEx& actor, unsigned range) {
    actor.counters[kTimer] = static_cast<short>(RandomRange(range));
}

__forceinline void Move(CharacterEx& actor, short movement, int duration, unsigned range) {
    actor.counters[kMovement] = movement;
    actor.counters[kTimer] = static_cast<short>(duration + RandomRange(range));
}

__forceinline void WalkFor(CharacterEx& actor, bool forward, int duration, unsigned range) {
    if (forward) {
        actor.counters[kMovement] = kWalkRight + static_cast<short>(actor.direction == -1);
    } else {
        actor.counters[kMovement] = kWalkRight + static_cast<short>(actor.direction == 1);
    }
    actor.counters[kTimer] = static_cast<short>(duration + RandomRange(range));
}

__forceinline void DashFor(CharacterEx& actor, bool forward, int duration, unsigned range) {
    if (forward) {
        actor.counters[kMovement] = kDashAhead + static_cast<short>(actor.direction == -1);
    } else {
        actor.counters[kMovement] = kDashAhead + static_cast<short>(actor.direction == 1);
    }
    actor.counters[kTimer] = static_cast<short>(duration + RandomRange(range));
}

// The random ranges intentionally leave gaps. Missing a roll may earn a
// delay, depending on the distance and on whether either fighter is airborne.
__forceinline void GroundMovement(CharacterEx& actor, float dx, bool dash_shots) {
    if (dx <= (dash_shots ? 80 : 90)) {
        if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 9) {
            actor.counters[kMovement] = kJumpUp;
            return;
        }
        if (actor.counters[kStep] >= 10 && actor.counters[kStep] <= 14) {
            actor.counters[kMovement] = kHighJumpUp;
            return;
        }
        if (actor.counters[kStep] >= 15 && actor.counters[kStep] <= 29) {
            actor.counters[kMovement] = kJumpRight;
            return;
        }
        if (actor.counters[kStep] >= 30 && actor.counters[kStep] <= 39) {
            actor.counters[kMovement] = kHighJumpAway;
            return;
        }
        if (BackToCorner(actor)) {
            if (actor.counters[kStep] >= 40 && actor.counters[kStep] <= 44) {
                actor.counters[kMovement] = kJumpAhead;
                return;
            }
            if (actor.counters[kStep] >= 45 && actor.counters[kStep] <= 49) {
                actor.counters[kMovement] = kHighJumpAhead;
                return;
            }
        }
        if (actor.counters[kStep] >= 50 && actor.counters[kStep] <= 74) {
            WalkFor(actor, false, 15, 30);
        } else if (actor.counters[kStep] >= 75 && actor.counters[kStep] <= 89 &&
                   RoomBehind(actor)) {
            DashFor(actor, false, 0, 30);
        } else {
            Delay(actor, 10);
        }
    } else if (dx <= (dash_shots ? 150 : 240)) {
        if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 2) {
            actor.counters[kMovement] = kJumpUp;
            return;
        }
        if (actor.counters[kStep] >= 3 && actor.counters[kStep] <= 5) {
            actor.counters[kMovement] = kHighJumpUp;
            return;
        }
        if (actor.counters[kStep] >= 6 && actor.counters[kStep] <= 8) {
            actor.counters[kMovement] = kJumpRight;
            return;
        }
        if (actor.counters[kStep] >= 9 && actor.counters[kStep] <= 11) {
            actor.counters[kMovement] = kHighJumpAway;
            return;
        }
        if (actor.counters[kStep] >= 12 && actor.counters[kStep] <= 14) {
            actor.counters[kMovement] = kJumpAhead;
            return;
        }
        if (actor.counters[kStep] >= 15 && actor.counters[kStep] <= 17) {
            actor.counters[kMovement] = kHighJumpAhead;
            return;
        }
        if (BackToCorner(actor)) {
            if (actor.counters[kStep] >= 20 && actor.counters[kStep] <= 24) {
                actor.counters[kMovement] = kJumpAhead;
                return;
            }
            if (actor.counters[kStep] >= 25 && actor.counters[kStep] <= 29) {
                actor.counters[kMovement] = kHighJumpAhead;
                return;
            }
        }
        if (actor.counters[kStep] >= 30 && actor.counters[kStep] <= 39) {
            WalkFor(actor, true, 15, 30);
        } else if (actor.counters[kStep] >= 40 && actor.counters[kStep] <= 54) {
            DashFor(actor, true, 15, 30);
        } else if (actor.counters[kStep] >= 55 && actor.counters[kStep] <= 69) {
            WalkFor(actor, false, 15, 30);
        } else if (actor.counters[kStep] >= 70 && actor.counters[kStep] <= 89) {
            DashFor(actor, false, 0, 30);
        } else {
            Delay(actor, 10);
        }
    } else if (dx >= 520) {
        if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 4) {
            actor.counters[kMovement] = kJumpUp;
        } else if (actor.counters[kStep] >= 5 && actor.counters[kStep] <= 9) {
            actor.counters[kMovement] = kHighJumpUp;
        } else if (actor.counters[kStep] >= 10 && actor.counters[kStep] <= 14) {
            actor.counters[kMovement] = kJumpRight;
        } else if (actor.counters[kStep] >= 15 && actor.counters[kStep] <= 17) {
            actor.counters[kMovement] = kHighJumpAway;
        } else if (actor.counters[kStep] >= 18 && actor.counters[kStep] <= 24) {
            actor.counters[kMovement] = kJumpAhead;
        } else if (actor.counters[kStep] >= 25 && actor.counters[kStep] <= 29) {
            actor.counters[kMovement] = kHighJumpAhead;
        } else if (actor.counters[kStep] >= 30 && actor.counters[kStep] <= 44) {
            WalkFor(actor, true, 30, 30);
        } else if (actor.counters[kStep] >= 45 && actor.counters[kStep] <= 79) {
            Move(actor, kDashAhead, 60, 30);
        } else if (actor.counters[kStep] >= 80 && actor.counters[kStep] <= 82 &&
                   RoomBehind(actor)) {
            WalkFor(actor, false, 15, 30);
        } else if (actor.counters[kStep] >= 83 && actor.counters[kStep] <= 89 &&
                   RoomBehind(actor)) {
            DashFor(actor, false, 0, 30);
        } else {
            Delay(actor, 10);
        }
    } else if (dx >= (dash_shots ? 300 : 240)) {
        if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 2) {
            actor.counters[kMovement] = kJumpUp;
            return;
        }
        if (actor.counters[kStep] >= 3 && actor.counters[kStep] <= 5) {
            actor.counters[kMovement] = kHighJumpUp;
            return;
        }
        if (actor.counters[kStep] >= 6 && actor.counters[kStep] <= 8) {
            actor.counters[kMovement] = kJumpRight;
            return;
        }
        if (actor.counters[kStep] >= 9 && actor.counters[kStep] <= 11) {
            actor.counters[kMovement] = kHighJumpAway;
            return;
        }
        if (actor.counters[kStep] >= 12 && actor.counters[kStep] <= 15) {
            actor.counters[kMovement] = kJumpAhead;
            return;
        }
        if (actor.counters[kStep] >= 16 && actor.counters[kStep] <= 18) {
            actor.counters[kMovement] = kHighJumpAhead;
            return;
        }
        if (BackToCorner(actor)) {
            if (actor.counters[kStep] >= 20 && actor.counters[kStep] <= 29) {
                actor.counters[kMovement] = kJumpAhead;
                return;
            }
            if (actor.counters[kStep] >= 30 && actor.counters[kStep] <= 39) {
                actor.counters[kMovement] = kHighJumpAhead;
                return;
            }
        }
        if (actor.counters[kStep] >= 40 && actor.counters[kStep] <= (dash_shots ? 44 : 54)) {
            WalkFor(actor, true, 10, 30);
        } else if (actor.counters[kStep] >= (dash_shots ? 45 : 55) && actor.counters[kStep] <= 79) {
            DashFor(actor, true, 0, 30);
        } else if (actor.counters[kStep] >= 80 && actor.counters[kStep] <= 84) {
            WalkFor(actor, false, 10, 30);
        } else if (actor.counters[kStep] >= 85 && actor.counters[kStep] <= 99) {
            DashFor(actor, false, 0, 30);
        } else {
            Delay(actor, 10);
        }
    }
}

__forceinline void MoveUnderOpponent(CharacterEx& actor, float dx, float dy, bool dash_shots) {
    if (dx <= 90) {
        if (dy > 100) {
            if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 6) {
                actor.counters[kMovement] = kJumpUp;
                return;
            }
            if (actor.counters[kStep] >= 7 && actor.counters[kStep] <= 10 && dy >= 200) {
                actor.counters[kMovement] = kHighJumpUp;
                return;
            }
            if (actor.counters[kStep] >= 11 && actor.counters[kStep] <= 18) {
                actor.counters[kMovement] = kJumpRight;
                return;
            }
            if (actor.counters[kStep] >= 19 && actor.counters[kStep] <= 24 && dy >= 200) {
                actor.counters[kMovement] = kHighJumpAway;
                return;
            }
        }
        if (BackToCorner(actor) && actor.counters[kStep] >= 25 && actor.counters[kStep] <= 49 &&
            dy >= 250) {
            DashFor(actor, true, 15, 30);
        } else if (actor.counters[kStep] >= 50 && actor.counters[kStep] <= 69) {
            WalkFor(actor, false, 15, 30);
        } else if (actor.counters[kStep] >= 70 && actor.counters[kStep] <= 74) {
            DashFor(actor, false, 0, 30);
        } else {
            Delay(actor, 10);
        }
    } else if (dx <= (dash_shots ? 180 : 240)) {
        if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 6) {
            actor.counters[kMovement] = kJumpUp;
        } else if (actor.counters[kStep] >= 7 && actor.counters[kStep] <= 10 && dy >= 200) {
            actor.counters[kMovement] = kHighJumpUp;
        } else if (actor.counters[kStep] >= 11 && actor.counters[kStep] <= 18) {
            actor.counters[kMovement] = kJumpRight;
        } else if (actor.counters[kStep] >= 19 && actor.counters[kStep] <= 24 && dy >= 200) {
            actor.counters[kMovement] = kHighJumpAway;
        } else if (BackToCorner(actor) && actor.counters[kStep] >= 35 &&
                   actor.counters[kStep] <= 50 && dy >= 400) {
            DashFor(actor, true, 15, 30);
        } else if (actor.counters[kStep] >= 50 && actor.counters[kStep] <= 69) {
            WalkFor(actor, false, 15, 30);
        } else if (actor.counters[kStep] >= 70 && actor.counters[kStep] <= 74) {
            DashFor(actor, false, 0, 30);
        } else {
            Delay(actor, 10);
        }
    } else if (dx >= 520) {
        if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 9) {
            actor.counters[kMovement] = kJumpUp;
        } else if (actor.counters[kStep] >= 10 && actor.counters[kStep] <= 19) {
            actor.counters[kMovement] = kHighJumpUp;
        } else if (actor.counters[kStep] >= 20 && actor.counters[kStep] <= 24) {
            actor.counters[kMovement] = kJumpRight;
        } else if (actor.counters[kStep] >= 25 && actor.counters[kStep] <= 29) {
            actor.counters[kMovement] = kHighJumpAway;
        } else if (actor.counters[kStep] >= 30 && actor.counters[kStep] <= 39) {
            actor.counters[kMovement] = kJumpAhead;
        } else if (actor.counters[kStep] >= 40 && actor.counters[kStep] <= 49) {
            actor.counters[kMovement] = kHighJumpAhead;
        } else if (actor.counters[kStep] >= 50 && actor.counters[kStep] <= 54) {
            WalkFor(actor, true, 15, 30);
        } else if (actor.counters[kStep] >= 55 && actor.counters[kStep] <= 95) {
            DashFor(actor, true, 45, 30);
        } else {
            Delay(actor, 10);
        }
    } else if (dx >= (dash_shots ? 300 : 240)) {
        if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 6) {
            actor.counters[kMovement] = kJumpUp;
            return;
        }
        if (actor.counters[kStep] >= 7 && actor.counters[kStep] <= 12) {
            actor.counters[kMovement] = kHighJumpUp;
            return;
        }
        if (actor.counters[kStep] >= 13 && actor.counters[kStep] <= 20) {
            actor.counters[kMovement] = kJumpRight;
            return;
        }
        if (actor.counters[kStep] >= 21 && actor.counters[kStep] <= 30) {
            actor.counters[kMovement] = kHighJumpAway;
            return;
        }
        if (BackToCorner(actor)) {
            if (actor.counters[kStep] >= 40 && actor.counters[kStep] <= 49) {
                actor.counters[kMovement] = kJumpAhead;
                return;
            }
            if (actor.counters[kStep] >= 50 && actor.counters[kStep] <= 59) {
                actor.counters[kMovement] = kHighJumpAhead;
                return;
            }
        }
        if (actor.counters[kStep] >= 60 && actor.counters[kStep] <= 64) {
            WalkFor(actor, true, 10, 30);
        } else if (actor.counters[kStep] >= 65 && actor.counters[kStep] <= 79) {
            DashFor(actor, true, 20, 30);
        } else if (actor.counters[kStep] >= 80 && actor.counters[kStep] <= 89) {
            WalkFor(actor, false, 10, 40);
        } else if (actor.counters[kStep] >= 90 && actor.counters[kStep] <= 99) {
            DashFor(actor, false, 0, 10);
        } else {
            Delay(actor, 10);
        }
    }
}

// Which distance bands to use for the next movement roll.
enum Spacing {
    kStandard,
    kDashShots,
    kDolls
};

__forceinline void MoveAboveOpponent(CharacterEx& actor, float dx, float dy, Spacing spacing) {
    // The original rechecks the target's grounded state on this path.
    if (actor.opponent->position.y != 0) {
        return;
    }
    if (dx <= (spacing == kDolls ? 110 : spacing == kDashShots ? 120 : 90)) {
        if (BackToCorner(actor)) {
            if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 29 && dy > 200) {
                DashFor(actor, true, 15, 30);
                return;
            }
            if (actor.counters[kStep] >= 30 && actor.counters[kStep] <= 44) {
                Move(actor, kFlyUpForward, 15, 30);
                return;
            }
        }
        if (actor.counters[kStep] >= 45 && actor.counters[kStep] <= 59 && dy > 150) {
            DashFor(actor, false, 0, 30);
        } else {
            Delay(actor, 60);
        }
    } else if (dx <= (spacing == kDolls ? 480 : 240)) {
        if (BackToCorner(actor)) {
            if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 29 && dy > 100) {
                DashFor(actor, true, 0, 30);
                return;
            }
            if (actor.counters[kStep] >= 30 && actor.counters[kStep] <= 44) {
                Move(actor, kFlyUpForward, 15, 30);
                return;
            }
        }
        if (actor.counters[kStep] >= 45 && actor.counters[kStep] <= 54) {
            DashFor(actor, true, 20, 30);
        } else if (actor.counters[kStep] >= 55 && actor.counters[kStep] <= 64) {
            DashFor(actor, false, 0, 30);
        } else {
            Delay(actor, 40);
        }
    } else if (dx >= (spacing == kDolls ? 600 : 520)) {
        if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 34) {
            DashFor(actor, true, 20, 30);
        } else if (actor.counters[kStep] >= 35 && actor.counters[kStep] <= 39) {
            DashFor(actor, false, 10, 30);
        } else {
            Delay(actor, 10);
        }
    } else if (dx >= (spacing == kDashShots ? 300 : 240)) {
        if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 9) {
            DashFor(actor, true, 15, 15);
        } else if (actor.counters[kStep] >= 10 && actor.counters[kStep] <= 19) {
            Move(actor, kFlyUpForward, 30, 30);
        } else if (actor.counters[kStep] >= 20 && actor.counters[kStep] <= 24) {
            Move(actor, kFlyUp, 20, 30);
        } else if (actor.counters[kStep] >= 45 && actor.counters[kStep] <= 54) {
            DashFor(actor, true, 0, 30);
        } else if (actor.counters[kStep] >= 55 && actor.counters[kStep] <= 64) {
            DashFor(actor, false, 15, 20);
        } else {
            Delay(actor, 10);
        }
    }
}

__forceinline void AirMovement(CharacterEx& actor, float dx, float dy, Spacing spacing) {
    if (dx <= (spacing == kDolls ? 110 : spacing == kDashShots ? 100 : 90)) {
        if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 5) {
            DashFor(actor, false, 0, 30);
            return;
        }
        if (dy > 320) {
            if (actor.position.y < actor.opponent->position.y) {
                if (actor.counters[kStep] >= 5 && actor.counters[kStep] <= 9) {
                    Move(actor, kFlyUp, 15, 30);
                    return;
                }
                if (actor.counters[kStep] >= 10 && actor.counters[kStep] <= 14) {
                    Move(actor, kFlyUpForward, 15, 30);
                    return;
                }
                if (actor.counters[kStep] >= 15 && actor.counters[kStep] <= 24) {
                    DashFor(actor, true, 0, 30);
                    return;
                }
            }
            if (actor.position.y > actor.opponent->position.y) {
                if (actor.counters[kStep] >= 25 && actor.counters[kStep] <= 27) {
                    Move(actor, kFlyDown, 5, 20);
                    return;
                }
                if (actor.counters[kStep] >= 28 && actor.counters[kStep] <= 31) {
                    Move(actor, kFlyDownForward, 5, 20);
                    return;
                }
                if (actor.counters[kStep] >= 32 && actor.counters[kStep] <= 35) {
                    Move(actor, kFlyDownBack, 5, 20);
                    return;
                }
                if (actor.counters[kStep] >= 36 && actor.counters[kStep] <= 39) {
                    DashFor(actor, false, 0, 30);
                    return;
                }
            }
        }
        Delay(actor, 60);
    } else if (dx <= (spacing == kDolls ? 480 : 240)) {
        if (BackToCorner(actor)) {
            if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 14 &&
                actor.position.y > actor.opponent->position.y) {
                Move(actor, kFlyUpForward, 15, 30);
                return;
            }
            if (actor.counters[kStep] >= 15 && actor.counters[kStep] <= 29 && dy > 150) {
                DashFor(actor, true, 0, 30);
                return;
            }
        }
        if (actor.counters[kStep] >= 30 && actor.counters[kStep] <= 34) {
            DashFor(actor, true, 0, 30);
        } else if (actor.counters[kStep] >= 35 && actor.counters[kStep] <= 44) {
            DashFor(actor, false, 0, 30);
        } else if (actor.counters[kStep] >= 45 && actor.counters[kStep] <= 47) {
            Move(actor, kFlyDown, 5, 20);
        } else if (actor.counters[kStep] >= 48 && actor.counters[kStep] <= 50) {
            Move(actor, kFlyDownForward, 5, 20);
        } else if (actor.counters[kStep] >= 51 && actor.counters[kStep] <= 54) {
            Move(actor, kFlyDownBack, 5, 20);
        } else {
            Delay(actor, 60);
        }
    } else if (dx >= (spacing == kDolls ? 600 : 520)) {
        if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 3) {
            DashFor(actor, true, 0, 30);
        } else if (actor.counters[kStep] >= 4 && actor.counters[kStep] <= 5) {
            DashFor(actor, false, 0, 30);
        } else {
            Delay(actor, 30);
        }
    } else if (dx >= (spacing == kDolls ? 320 : spacing == kDashShots ? 300 : 240)) {
        if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 4) {
            DashFor(actor, true, 0, 30);
        } else if (actor.counters[kStep] >= 5 && actor.counters[kStep] <= 9) {
            DashFor(actor, false, 0, 30);
        } else if (actor.counters[kStep] >= 45 && actor.counters[kStep] <= 47) {
            Move(actor, kFlyDown, 5, 20);
        } else if (actor.counters[kStep] >= 48 && actor.counters[kStep] <= 50) {
            Move(actor, kFlyDownForward, 5, 20);
        } else if (actor.counters[kStep] >= 51 && actor.counters[kStep] <= 54) {
            Move(actor, kFlyDownBack, 5, 20);
        } else {
            Delay(actor, 40);
        }
    }
}

template<Spacing spacing>
__forceinline void PlanGround(CharacterEx& actor, float dx, float dy) {
    if (actor.opponent->position.y == 0) {
        GroundMovement(actor, dx, spacing == kDashShots);
    } else {
        MoveUnderOpponent(actor, dx, dy, spacing == kDashShots);
    }
}

template<Spacing spacing>
__forceinline void ChooseMovement(CharacterEx& actor, float dx, float dy) {
    if (actor.counters[kTimer] > 0) {
        return;
    }
    actor.counters[kStep] = static_cast<short>(RandomRange(100));

    if (actor.position.y == 0) {
        PlanGround<spacing>(actor, dx, dy);
    } else if (actor.opponent->position.y == 0) {
        MoveAboveOpponent(actor, dx, dy, spacing);
    } else {
        AirMovement(actor, dx, dy, spacing);
    }
}

// Jump, dash and flight end with a guaranteed delay. The extra random
// sample is still consumed, preserving the sequence on the next frame.
__forceinline void FinishMovement(CharacterEx& actor, unsigned threshold = 100) {
    actor.counters[kMovement] = kIdle;
    if (RandomRange(100) <= threshold) {
        Delay(actor, 60);
    }
}

__forceinline void HoldWalk(CharacterEx& actor, int horizontal) {
    actor.input.horizontal = horizontal;
    if (actor.counters[kTimer] <= 0) {
        FinishMovement(actor, 10);
    }
}

__forceinline void FinishJump(CharacterEx& actor) {
    if (actor.position.y > 0) {
        FinishMovement(actor);
    }
}

__forceinline void HoldJump(CharacterEx& actor, int horizontal) {
    actor.input.horizontal = horizontal;
    actor.input.vertical = -1;
    FinishJump(actor);
}

__forceinline void HoldFlight(CharacterEx& actor, int horizontal, int vertical) {
    actor.input.horizontal = horizontal;
    actor.input.vertical = vertical;
    actor.input.buttons[3] = 1;
    if (actor.action == Character::kFlight) {
        if (actor.counters[kTimer] <= 0) {
            FinishMovement(actor);
        }
    } else {
        actor.counters[kMovement] = kIdle;
    }
}

__forceinline void EnterDash(CharacterEx& actor, bool forward) {
    if (forward) {
        actor.input.horizontal = actor.direction;
        actor.input.vertical = 0;
        actor.movement_commands = actor.direction == 1 ?
            Character::kDoubleRight : Character::kDoubleLeft;
    } else {
        actor.input.horizontal = -actor.direction;
        actor.input.vertical = 0;
        actor.movement_commands = actor.direction == -1 ?
            Character::kDoubleRight : Character::kDoubleLeft;
    }
}

__forceinline void HoldDash(CharacterEx& actor, bool forward) {
    EnterDash(actor, forward);
    if (forward ? actor.action != Character::kDashForward &&
                  actor.action != Character::kAirDashForward
                : actor.action != Character::kDashBack &&
                  actor.action != Character::kAirDashBack) {
        actor.counters[kMovement] = kIdle;
    } else if (actor.counters[kTimer] <= 0) {
        FinishMovement(actor);
    }
}

__forceinline void RunAtOpponent(CharacterEx& actor, float dx, int button = 0) {
    EnterDash(actor, true);
    actor.input.buttons[0] = 0;
    actor.input.buttons[1] = 0;
    actor.input.buttons[2] = 0;
    actor.input.buttons[3] = 0;
    if (actor.counters[kTimer] <= 0) {
        FinishMovement(actor);
    } else if (actor.action == Character::kDashForward && dx < (button ? 320 : 220)) {
        actor.input.buttons[button] = 2;
    }
}

// A new choice starts on the following frame, so only a previously
// selected movement contributes a direction or a command here.
template<Spacing spacing>
__forceinline void ApplyMovement(CharacterEx& actor, float dx, float dy) {
    switch (actor.counters[kMovement]) {
    case kIdle:
        ChooseMovement<spacing>(actor, dx, dy);
        break;
    case kWalkRight:
        HoldWalk(actor, 1);
        break;
    case kWalkLeft:
        HoldWalk(actor, -1);
        break;
    case kJumpAhead:
        HoldJump(actor, actor.direction);
        break;
    case kJumpUp:
        HoldJump(actor, 0);
        break;
    case kJumpRight:
        HoldJump(actor, 1);
        break;
    case kHighJumpAhead:
        actor.movement_commands = Character::kHighJumpForward;
        FinishJump(actor);
        break;
    case kHighJumpUp:
        actor.movement_commands = Character::kHighJump;
        FinishJump(actor);
        break;
    case kHighJumpAway:
        actor.movement_commands = Character::kHighJumpBack;
        FinishJump(actor);
        break;
    case kDashAhead:
        HoldDash(actor, true);
        break;
    case kDashAway:
        HoldDash(actor, false);
        break;
    case kFlyUpForward:
        HoldFlight(actor, actor.direction, -1);
        break;
    case kFlyUp:
        HoldFlight(actor, 0, -1);
        break;
    case kFlyUpBack:
        HoldFlight(actor, -actor.direction, -1);
        break;
    case kFlyForward:
        HoldFlight(actor, actor.direction, 0);
        break;
    case kFlyBack:
        HoldFlight(actor, -actor.direction, 0);
        break;
    case kFlyDownForward:
        HoldFlight(actor, actor.direction, 1);
        break;
    case kFlyDown:
        HoldFlight(actor, 0, 1);
        break;
    case kFlyDownBack:
        HoldFlight(actor, -actor.direction, 1);
        break;
    case kRunningAttack:
        RunAtOpponent(actor, dx);
        break;
    }
}

} // namespace cpu
