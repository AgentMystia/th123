#include "fighters/cpu_attack.h"
#include "fighters/alice.h"
#include "fighters/story_input.h"

#include <cstdlib>

namespace cpu {

__forceinline void AliceDash(CharacterEx& actor, float dx, float dy) {
    if (!actor.counters[kAttack]) {
        actor.counters[kAttack] = 100;
        if (dx >= 700) {
            actor.counters[kAttack] = static_cast<short>(RandomRange(100) + 1);
        }
    }
    if (!FacingOpponent(actor) || actor.counters[kAttack] < 50) {
        return;
    }
    if (dx < 220 && RandomRange(1000) < 100 && dy < 50) {
        actor.input.horizontal = actor.direction;
        actor.input.buttons[0] = 2;
        return;
    }
    if (dx >= 400 && dx <= 600 && dy < 80 && RandomRange(1000) < 50) {
        actor.input.horizontal = actor.direction;
        actor.input.buttons[1] = 2;
        return;
    }
    if (dx >= 500 && dx <= 650 && dy == 0 && RandomRange(1000) < 30) {
        actor.input.horizontal = actor.direction;
        actor.input.buttons[2] = 2;
    }
}

__forceinline void AliceRoll(CharacterEx& actor, unsigned range, bool delayed = false) {
    if (actor.collision == AttackObject::kNoContact) {
        actor.counters[kAttack] = 0;
    } else if (actor.collision != AttackObject::kParried && !actor.counters[kAttack]) {
        actor.counters[kAttack] = static_cast<short>(RandomRange(range));
        if (delayed) {
            actor.counters[kStep] = static_cast<short>(RandomRange(30));
            actor.counters[kChoice] = 0;
        }
    }
}

__forceinline bool AliceCard(CharacterEx& actor, int id, unsigned rate) {
    if (RandomRange(1000) < rate && actor.hand[0].id == id) {
        actor.input.buttons[5] = 2;
        return true;
    }
    return false;
}

__forceinline bool AliceSkills(CharacterEx& actor, unsigned rate, int cost, int first, int second) {
    if (RandomRange(1000) <= rate && actor.spirit >= cost) {
        actor.skill_commands = first;
        return true;
    }
    if (RandomRange(1000) <= rate && actor.spirit >= cost) {
        actor.skill_commands = second;
        return true;
    }
    return false;
}

__forceinline void AliceRun(CharacterEx& actor) {
    actor.counters[kMovement] = kRunningAttack;
    actor.counters[kTimer] = static_cast<short>(RandomRange(20) + 10);
}

__forceinline void AliceAntiAir(CharacterEx& actor, float dx, float dy) {
    if (dx < 520 && dx > 240 && AliceSkills(actor, 5, 900, 32, 64)) {
        return;
    }
    if (dx > 500 && AliceSkills(actor, 10, 600, 2, 4)) {
        return;
    }
    if (actor.cards > 0) {
        if ((dx > 300 && AliceCard(actor, 203, 10)) ||
            (dx > 240 && dx < 720 && dy < 250 && AliceCard(actor, 201, 10)) ||
            (dx > 200 && dx < 520 && dy < 300 && AliceCard(actor, 204, 10))) {
            return;
        }
        if (dx > 600) {
            if (RandomRange(1000) < 2 && actor.hand[0].id == 202 && dy < 50) {
                actor.input.buttons[5] = 2;
                return;
            }
            if (RandomRange(1000) < 2 && actor.hand[0].id == 205 && dy < 150) {
                actor.input.buttons[5] = 2;
                return;
            }
        }
        if (dx > 300 && RandomRange(1000) < 3 && actor.hand[0].id == 206 && dy < 400) {
            actor.input.buttons[5] = 2;
            return;
        }
    }
    if (dx <= 300 && dx >= 100 && dy > 50 && dy < 150 && RandomRange(1000) < 10) {
        actor.input.buttons[0] = 2;
        actor.input.horizontal = actor.direction;
        actor.input.vertical = 1;
        return;
    }
    if (RandomRange(1000) < 75 && dx < 350 && dx > 80 && dy < 75) {
        AliceRun(actor);
        return;
    }
    if (actor.counters[kRoll] > actor.spirit) {
        return;
    }
    if (dx >= 400 && dy < 200 && RandomRange(1000) <= 5) {
        actor.input.buttons[1] = 2;
        actor.input.vertical = 0;
        actor.input.horizontal = 0;
        return;
    }
    if (dx >= 250) {
        if (RandomRange(1000) <= 5) {
            actor.input.buttons[2] = 2;
            actor.input.vertical = 0;
            actor.input.horizontal = 0;
        } else if (RandomRange(1000) <= 5) {
            actor.input.buttons[2] = 2;
            actor.input.vertical = 1;
            actor.input.horizontal = 0;
        }
    }
}

__forceinline void AliceAir(CharacterEx& actor, float dx, float dy) {
    if (dx < 240 && dx > 120 && dy < 80 && AliceSkills(actor, 5, 600, 32, 64)) {
        return;
    }
    if (dx <= 120 * (1 + (actor.speed.x > 0)) &&
        dy < 100 + 150 * (actor.position.y < actor.opponent->position.y && actor.speed.y > 0) &&
        RandomRange(1000) < 20) {
        actor.input.buttons[0] = 2;
        actor.input.vertical = 0;
        actor.input.horizontal = 0;
        return;
    }
    if (dx <= 300 && dx <= 150 && dy < 80 && RandomRange(1000) < 10) {
        actor.input.buttons[0] = 2;
        actor.input.horizontal = actor.direction;
        actor.input.vertical = 0;
        return;
    }
    if (dx <= 180 + 120 * (actor.speed.x > 0) &&
        dy < 50 * (3 + (actor.speed.y < 0 && actor.position.y > actor.opponent->position.y)) &&
        RandomRange(1000) < 75) {
        actor.input.buttons[0] = 2;
        actor.input.vertical = 1;
        actor.input.horizontal = 0;
        return;
    }
    if (actor.counters[kRoll] > actor.spirit) {
        return;
    }
    if (dx > 120 + 180 * (dy < 200) && RandomRange(1000) < 50) {
        actor.input.buttons[1] = 2;
        actor.input.vertical = -static_cast<short>(Atan2(
            actor.opponent->position.y - actor.position.y,
            (actor.opponent->position.x - actor.position.x) * actor.direction)) >= 40;
        actor.input.horizontal = 0;
    }
    if (dx > 250) {
        if (RandomRange(1000) < 5) {
            actor.input.buttons[2] = 2;
            actor.input.vertical = 0;
            actor.input.horizontal = 0;
        }
        if (RandomRange(1000) < 5 && dx > 480) {
            actor.input.buttons[2] = 2;
            actor.input.vertical = 0;
            actor.input.horizontal = actor.direction;
        }
        if (RandomRange(1000) < 25 && dy > 100 && dx > 300) {
            actor.input.buttons[2] = 2;
            actor.input.vertical = 1;
            actor.input.horizontal = 0;
        }
    }
}
__forceinline void AliceSelect(Alice& actor, float dx, float dy) {
    if (!actor.counters[kChoice]) {
        actor.counters[kChoice] = static_cast<short>(RandomRange(100));
    }
    if (!FacingOpponent(actor) ||
        (actor.opponent->action > 95 && actor.opponent->action < 140)) {
        return;
    }
    if (actor.position.y == 0) {
        if (actor.opponent->position.y == 0) {
            if (actor.cards > 0) {
                if ((dx > 200 && AliceCard(actor, 200, 5)) ||
                    (dx > 300 && dx < 960 && AliceCard(actor, 201, 5)) ||
                    (dx > 600 && AliceCard(actor, 202, 2)) ||
                    (dx > 200 && AliceCard(actor, 203, 5)) ||
                    (dx > 200 && dx < 600 && AliceCard(actor, 204, 3)) ||
                    (dx > 600 && AliceCard(actor, 205, 2)) ||
                    (dx > 300 && AliceCard(actor, 206, 3))) {
                    return;
                }
            }
            if (dx < 540 && dx > 120 && AliceSkills(actor, 10, 800, 32, 64)) {
                return;
            }
            if (dx > 400 && AliceSkills(actor, 10, 600, 2, 4)) {
                return;
            }
            if (dx <= 800 && dx >= 400 && RandomRange(1000) < 15 && actor.spirit >= 600) {
                actor.skill_commands = 1024;
                return;
            }
            if (actor.unknown_890[1] > 0 && RandomRange(1000) < 15 && actor.spirit >= 400) {
                actor.skill_commands = 0x40000000;
                return;
            }
            if (dx <= 110) {
                if (RandomRange(1000) < 60) {
                    actor.input.buttons[0] = 2;
                    actor.input.vertical = 0;
                    actor.input.horizontal = 0;
                    return;
                }
                if (dx > 80 && RandomRange(1000) < 40) {
                    actor.input.buttons[0] = 2;
                    actor.input.vertical = 1;
                    actor.input.horizontal = 0;
                    return;
                }
            }
            if (RandomRange(1000) < 75 && dx < 350 && dx > 80) {
                AliceRun(actor);
            } else {
                if (dx <= 300 && dx >= 60) {
                    if (RandomRange(1000) < 20 && actor.spirit >= 600) {
                        actor.skill_commands = 512;
                        return;
                    }
                    if (dx < 210 && RandomRange(1000) < 50) {
                        actor.input.buttons[0] = 2;
                        actor.input.horizontal = actor.direction;
                        actor.input.vertical = 1;
                        return;
                    }
                }
                if (dx >= 250 && dx <= 500 && RandomRange(1000) < 70) {
                    actor.input.buttons[0] = 2;
                    actor.input.vertical = 0;
                    actor.input.horizontal = 0;
                    return;
                }
                if (dx >= 250 && dx <= 400 && RandomRange(1000) < 30) {
                    actor.input.buttons[0] = 2;
                    actor.input.horizontal = actor.direction;
                    actor.input.vertical = 0;
                    return;
                }
                if (actor.counters[kRoll] > actor.spirit) {
                    return;
                }
                if (dx >= 120 && RandomRange(1000) <= 5) {
                    actor.input.buttons[1] = 2;
                    actor.input.vertical = 0;
                    actor.input.horizontal = 0;
                    return;
                }
                if (dx >= 200 && RandomRange(1000) <= 5) {
                    actor.input.buttons[1] = 2;
                    actor.input.horizontal = actor.direction;
                    actor.input.vertical = 0;
                    return;
                }
                if (dx >= 400) {
                    if (RandomRange(1000) <= 5) {
                        actor.input.buttons[1] = 2;
                        actor.input.vertical = 0;
                        actor.input.horizontal = 0;
                    } else if (RandomRange(1000) <= 5) {
                        actor.input.buttons[1] = 2;
                        actor.input.horizontal = actor.direction;
                        actor.input.vertical = 0;
                    } else if (RandomRange(1000) <= 5) {
                        actor.input.buttons[1] = 2;
                        actor.input.vertical = 1;
                        actor.input.horizontal = 0;
                    }
                }
            }
        } else {
            AliceAntiAir(actor, dx, dy);
        }
    } else if (actor.opponent->position.y == 0) {
        AliceAir(actor, dx, dy);
    } else {
        AliceAir(actor, dx, dy);
    }
}

__forceinline void AliceGroundMovement(CharacterEx& actor, float dx) {
    if (dx <= 110) {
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
            WalkFor(actor, false, 30, 30);
        } else if (actor.counters[kStep] >= 75 && actor.counters[kStep] <= 89 &&
                   RoomBehind(actor)) {
            DashFor(actor, false, 0, 30);
        } else {
            Delay(actor, 10);
        }
    } else if (dx <= 480) {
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
        if (actor.counters[kStep] >= 15 && actor.counters[kStep] <= 16) {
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
    } else if (dx >= 650) {
        if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 2) {
            actor.counters[kMovement] = kJumpUp;
            return;
        }
        if (actor.counters[kStep] >= 3 && actor.counters[kStep] <= 12) {
            actor.counters[kMovement] = kHighJumpUp;
            return;
        }
        if (actor.counters[kStep] >= 13 && actor.counters[kStep] <= 14) {
            actor.counters[kMovement] = kJumpRight;
            return;
        }
        if (actor.counters[kStep] >= 15 && actor.counters[kStep] <= 17) {
            actor.counters[kMovement] = kHighJumpAway;
            return;
        }
        if (actor.counters[kStep] >= 18 && actor.counters[kStep] <= 26) {
            actor.counters[kMovement] = kJumpAhead;
            return;
        }
        if (actor.counters[kStep] >= 27 && actor.counters[kStep] <= 35) {
            actor.counters[kMovement] = kHighJumpAhead;
            return;
        }
        if (actor.counters[kStep] >= 36 && actor.counters[kStep] <= 44) {
            WalkFor(actor, true, 30, 30);
        } else if (actor.counters[kStep] >= 45 && actor.counters[kStep] <= 84) {
            Move(actor, kDashAhead, 60, 30);
        } else if (actor.counters[kStep] >= 85 && actor.counters[kStep] <= 86 &&
                   RoomBehind(actor)) {
            WalkFor(actor, false, 15, 30);
        } else if (actor.counters[kStep] >= 87 && actor.counters[kStep] <= 89 &&
                   RoomBehind(actor)) {
            DashFor(actor, false, 0, 30);
        } else {
            Delay(actor, 10);
        }
    } else if (dx >= 380) {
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
            if (actor.counters[kStep] >= 20 && actor.counters[kStep] <= 29) {
                actor.counters[kMovement] = kJumpAhead;
                return;
            }
            if (actor.counters[kStep] >= 30 && actor.counters[kStep] <= 39) {
                actor.counters[kMovement] = kHighJumpAhead;
                return;
            }
        }
        if (actor.counters[kStep] >= 30 && actor.counters[kStep] <= 54) {
            WalkFor(actor, true, 10, 30);
        } else if (actor.counters[kStep] >= 55 && actor.counters[kStep] <= 84) {
            DashFor(actor, true, 0, 30);
        } else if (actor.counters[kStep] >= 80 && actor.counters[kStep] <= 88) {
            WalkFor(actor, false, 30, 30);
        } else if (actor.counters[kStep] >= 88 && actor.counters[kStep] <= 99) {
            DashFor(actor, false, 0, 30);
        } else {
            Delay(actor, 10);
        }
    }
}

__forceinline void AliceMoveUnder(CharacterEx& actor, float dx, float dy) {
    if (dx <= 110) {
        if (dy > 100) {
            if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 1) {
                actor.counters[kMovement] = kJumpUp;
                return;
            }
            if (actor.counters[kStep] >= 2 && actor.counters[kStep] <= 3 && dy >= 200) {
                actor.counters[kMovement] = kHighJumpUp;
                return;
            }
            if (actor.counters[kStep] >= 4 && actor.counters[kStep] <= 5) {
                actor.counters[kMovement] = kJumpRight;
                return;
            }
            if (actor.counters[kStep] >= 6 && actor.counters[kStep] <= 10 && dy >= 200) {
                actor.counters[kMovement] = kHighJumpAway;
                return;
            }
        }
        if (BackToCorner(actor)) {
            if (actor.counters[kStep] >= 25 && actor.counters[kStep] <= 49 && dy >= 250) {
                DashFor(actor, true, 15, 30);
                return;
            }
        }
        if (actor.counters[kStep] >= 50 && actor.counters[kStep] <= 69) {
            WalkFor(actor, false, 20, 30);
        } else if (actor.counters[kStep] >= 70 && actor.counters[kStep] <= 79) {
            DashFor(actor, false, 0, 30);
        } else {
            Delay(actor, 10);
        }
    } else if (dx <= 480) {
        if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 2) {
            actor.counters[kMovement] = kJumpUp;
            return;
        }
        if (actor.counters[kStep] >= 3 && actor.counters[kStep] <= 6 && dy >= 200) {
            actor.counters[kMovement] = kHighJumpUp;
            return;
        }
        if (actor.counters[kStep] >= 7 && actor.counters[kStep] <= 10) {
            actor.counters[kMovement] = kJumpRight;
            return;
        }
        if (actor.counters[kStep] >= 11 && actor.counters[kStep] <= 16 && dy >= 200) {
            actor.counters[kMovement] = kHighJumpAway;
            return;
        }
        if (BackToCorner(actor)) {
            if (actor.counters[kStep] >= 35 && actor.counters[kStep] <= 50 && dy >= 400) {
                DashFor(actor, true, 15, 30);
                return;
            }
        }
        if (actor.counters[kStep] >= 50 && actor.counters[kStep] <= 69) {
            WalkFor(actor, false, 15, 30);
        } else if (actor.counters[kStep] >= 70 && actor.counters[kStep] <= 84) {
            WalkFor(actor, true, 15, 30);
        } else if (actor.counters[kStep] >= 85 && actor.counters[kStep] <= 94) {
            DashFor(actor, false, 0, 30);
        } else {
            Delay(actor, 10);
        }
    } else if (dx >= 580) {
        if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 3) {
            actor.counters[kMovement] = kJumpUp;
            return;
        }
        if (actor.counters[kStep] >= 4 && actor.counters[kStep] <= 9) {
            actor.counters[kMovement] = kHighJumpUp;
            return;
        }
        if (actor.counters[kStep] >= 10 && actor.counters[kStep] <= 11) {
            actor.counters[kMovement] = kJumpRight;
            return;
        }
        if (actor.counters[kStep] >= 12 && actor.counters[kStep] <= 13) {
            actor.counters[kMovement] = kHighJumpAway;
            return;
        }
        if (actor.counters[kStep] >= 14 && actor.counters[kStep] <= 20) {
            actor.counters[kMovement] = kJumpAhead;
            return;
        }
        if (actor.counters[kStep] >= 21 && actor.counters[kStep] <= 25) {
            actor.counters[kMovement] = kHighJumpAhead;
            return;
        }
        if (actor.counters[kStep] >= 40 && actor.counters[kStep] <= 54) {
            WalkFor(actor, true, 20, 30);
        } else if (actor.counters[kStep] >= 55 && actor.counters[kStep] <= 95) {
            DashFor(actor, true, 45, 30);
        } else {
            Delay(actor, 10);
        }
    } else if (dx >= 240) {
        if (actor.counters[kStep] >= 0 && actor.counters[kStep] <= 1) {
            actor.counters[kMovement] = kJumpUp;
            return;
        }
        if (actor.counters[kStep] >= 2 && actor.counters[kStep] <= 3) {
            actor.counters[kMovement] = kHighJumpUp;
            return;
        }
        if (actor.counters[kStep] >= 4 && actor.counters[kStep] <= 7) {
            actor.counters[kMovement] = kJumpRight;
            return;
        }
        if (actor.counters[kStep] >= 8 && actor.counters[kStep] <= 13) {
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
        if (actor.counters[kStep] >= 50 && actor.counters[kStep] <= 54) {
            WalkFor(actor, true, 10, 30);
        } else if (actor.counters[kStep] >= 55 && actor.counters[kStep] <= 79) {
            DashFor(actor, true, 20, 30);
        } else if (actor.counters[kStep] >= 80 && actor.counters[kStep] <= 94) {
            WalkFor(actor, false, 30, 40);
        } else if (actor.counters[kStep] >= 95 && actor.counters[kStep] <= 99) {
            DashFor(actor, false, 0, 10);
        } else {
            Delay(actor, 10);
        }
    }
}

template<>
__forceinline void PlanGround<kDolls>(CharacterEx& actor, float dx, float dy) {
    if (actor.opponent->position.y == 0) {
        AliceGroundMovement(actor, dx);
    } else {
        AliceMoveUnder(actor, dx, dy);
    }
}

__forceinline void DecideAlice(Alice& actor) {
    actor.movement_commands = 0;
    actor.skill_commands = 0;

    const float dx = static_cast<float>(
        std::abs(static_cast<int>(actor.opponent->position.x - actor.position.x)));
    const float dy = static_cast<float>(
        std::abs(static_cast<int>(actor.opponent->position.y - actor.position.y)));
    --actor.counters[kTimer];
    story::ClearInput(actor, false);
    if (actor.action > Character::kFirstHit - 1 && actor.action < Character::kFirstGuard) {
        story::ResetDecision(actor);
        if (RandomU32() % 100 <= 10) {
            actor.input.buttons[0] = 1;
            actor.input.horizontal = RandomRange(3) - 1;
        }
    }
    story::ResetAttack(actor);
    actor.counters[kRoll] = static_cast<short>(RandomRange(1000));
    if (actor.opponent->hp <= 0) {
        return;
    }
    switch (actor.action) {
    case Character::kDashForward:
        AliceDash(actor, dx, dy);
        break;
    case 300:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 10 && actor.counters[kAttack] <= 90) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
        }
        break;
    case 301:
        AliceRoll(actor, 200);
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 45) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 45 && actor.counters[kAttack] <= 55 && actor.spirit >= 400) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 55 && actor.counters[kAttack] <= 65 && actor.spirit >= 400) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 65 && actor.counters[kAttack] <= 75 &&
            actor.spirit >= 400 && actor.opponent->position.y == 0) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 75 && actor.counters[kAttack] <= 80 && actor.spirit >= 600) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 80 && actor.counters[kAttack] <= 85 && actor.spirit >= 600) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 85 && actor.counters[kAttack] <= 90 && actor.spirit >= 600) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
        }
        break;
    case 302:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 45 && actor.counters[kAttack] <= 55 && actor.spirit >= 400) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 55 && actor.counters[kAttack] <= 65 && actor.spirit >= 400) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 65 && actor.counters[kAttack] <= 75 &&
            actor.spirit >= 400 && actor.opponent->position.y == 0) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 75 && actor.counters[kAttack] <= 80 && actor.spirit >= 600) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 80 && actor.counters[kAttack] <= 85 && actor.spirit >= 600) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 85 && actor.counters[kAttack] <= 90 && actor.spirit >= 600) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 5 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 5 && actor.counters[kAttack] <= 10 && actor.spirit >= 400) {
            actor.skill_commands = 4;
            break;
        }
        if (actor.counters[kAttack] >= 10 && actor.counters[kAttack] <= 15 && actor.spirit >= 400) {
            actor.skill_commands = 512;
            break;
        }
        if (actor.counters[kAttack] >= 15 && actor.counters[kAttack] <= 20 &&
            actor.spirit >= 400 && actor.collision != AttackObject::kHitContact) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 20 && actor.counters[kAttack] <= 25 &&
            actor.spirit >= 400 && actor.collision != AttackObject::kHitContact) {
            actor.skill_commands = 64;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
                if (actor.collision != AttackObject::kHitContact) {
                    actor.input.buttons[5] = 2;
                }
                break;
            case 201:
                actor.input.buttons[5] = 2;
                break;
            case 202:
                actor.input.buttons[5] = 2;
                break;
            case 203:
                actor.input.buttons[5] = 2;
                break;
            case 204:
                actor.input.buttons[5] = 2;
                break;
            case 205:
                actor.input.buttons[5] = 2;
                break;
            }
        }
        break;
    case 303:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 40 && actor.counters[kAttack] <= 50 && dx > 250) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 50 && actor.counters[kAttack] <= 55 && dx > 100) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 55 && actor.counters[kAttack] <= 65 && actor.spirit >= 400) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 65 && actor.counters[kAttack] <= 75 && actor.spirit >= 400) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
        }
        break;
    case 304:
        AliceRoll(actor, 200);
        if (actor.counters[kAttack] >= 45 && actor.counters[kAttack] <= 65 && actor.spirit >= 400) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 65 && actor.counters[kAttack] <= 70 &&
            actor.spirit >= 400 && actor.opponent->position.y == 0) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 75 && actor.counters[kAttack] <= 80 && actor.spirit >= 600) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 80 && actor.counters[kAttack] <= 85 && actor.spirit >= 600) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 85 && actor.counters[kAttack] <= 90 && actor.spirit >= 600) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 5 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 5 && actor.counters[kAttack] <= 10 && actor.spirit >= 400) {
            actor.skill_commands = 4;
            break;
        }
        if (actor.counters[kAttack] >= 10 && actor.counters[kAttack] <= 15 && actor.spirit >= 400) {
            actor.skill_commands = 512;
            break;
        }
        if (actor.counters[kAttack] >= 15 && actor.counters[kAttack] <= 20 &&
            actor.spirit >= 400 && actor.collision != AttackObject::kHitContact) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 20 && actor.counters[kAttack] <= 25 &&
            actor.spirit >= 400 && actor.collision != AttackObject::kHitContact) {
            actor.skill_commands = 64;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
            case 203:
                if (actor.collision != AttackObject::kHitContact) {
                    actor.input.buttons[5] = 2;
                }
                break;
            case 201:
                actor.input.buttons[5] = 2;
                break;
            case 204:
                actor.input.buttons[5] = 2;
                break;
            }
        }
        break;
    case 305:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 65 && actor.counters[kAttack] <= 75 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 75 && actor.counters[kAttack] <= 80 && actor.spirit >= 400) {
            actor.skill_commands = 512;
            break;
        }
        if (actor.counters[kAttack] >= 80 && actor.counters[kAttack] <= 85 && actor.spirit >= 400) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 85 && actor.counters[kAttack] <= 90 && actor.spirit >= 400) {
            actor.skill_commands = 64;
            break;
        }
        if (actor.counters[kAttack] >= 90 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 201:
                actor.input.buttons[5] = 2;
                break;
            case 204:
                actor.input.buttons[5] = 2;
                break;
            case 202:
                if (actor.collision == AttackObject::kHitContact) {
                    actor.input.buttons[5] = 2;
                }
                break;
            case 205:
                if (actor.collision == AttackObject::kHitContact) {
                    actor.input.buttons[5] = 2;
                }
                break;
            }
        }
        break;
    case 306:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 5 && dy < 50) {
            actor.input.buttons[0] = 1;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 5 && actor.counters[kAttack] <= 10) {
            actor.input.buttons[0] = 1;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 15 && actor.counters[kAttack] <= 20 && actor.spirit >= 300) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = -static_cast<short>(Atan2(
                actor.opponent->position.y - actor.position.y,
                (actor.opponent->position.x - actor.position.x) * actor.direction)) >= 30;
            break;
        }
        if (actor.counters[kAttack] >= 20 && actor.counters[kAttack] <= 22 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 23 && actor.counters[kAttack] <= 24 && actor.spirit >= 400) {
            actor.skill_commands = 4;
            break;
        }
        if (actor.counters[kAttack] >= 25 && actor.counters[kAttack] <= 30 && actor.spirit >= 800) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 35 && actor.spirit >= 800) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 35 && actor.counters[kAttack] <= 40 && actor.spirit >= 800) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 40 && actor.counters[kAttack] <= 60 && actor.spirit >= 700) {
            actor.skill_commands = 32;
        }
        break;
    case 307:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 40 && actor.spirit >= 300) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = -static_cast<short>(Atan2(
                actor.opponent->position.y - actor.position.y,
                (actor.opponent->position.x - actor.position.x) * actor.direction)) >= 30;
            break;
        }
        if (actor.counters[kAttack] >= 40 && actor.counters[kAttack] <= 45 && actor.spirit >= 800) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 45 && actor.counters[kAttack] <= 50 && actor.spirit >= 800) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 50 && actor.counters[kAttack] <= 55 && actor.spirit >= 800) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 55 && actor.counters[kAttack] <= 60 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 60 && actor.counters[kAttack] <= 65 && actor.spirit >= 400) {
            actor.skill_commands = 4;
            break;
        }
        if (actor.counters[kAttack] >= 65 && actor.counters[kAttack] <= 80 && actor.spirit >= 700) {
            actor.skill_commands = 32;
        }
        break;
    case 308:
        AliceRoll(actor, 200);
        if (actor.counters[kAttack] >= 50 && actor.counters[kAttack] <= 70 && actor.spirit >= 300) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = -static_cast<short>(Atan2(
                actor.opponent->position.y - actor.position.y,
                (actor.opponent->position.x - actor.position.x) * actor.direction)) >= 30;
            break;
        }
        if (actor.counters[kAttack] >= 70 && actor.counters[kAttack] <= 75 && actor.spirit >= 800) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 75 && actor.counters[kAttack] <= 80 && actor.spirit >= 800) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 80 && actor.counters[kAttack] <= 85 && actor.spirit >= 800) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 85 && actor.counters[kAttack] <= 90 && actor.spirit >= 400) {
            actor.movement_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 90 && actor.counters[kAttack] <= 95 && actor.spirit >= 400) {
            actor.movement_commands = 4;
        }
        break;
    case 320:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 90) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
        }
        break;
    case 321:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 50) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 50 && actor.counters[kAttack] <= 60) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 60 && actor.counters[kAttack] <= 70 && actor.spirit >= 400) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 70 && actor.counters[kAttack] <= 80 &&
            actor.spirit >= 400 && actor.opponent->position.y == 0) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
        }
        break;
    case 400:
    case 401:
        AliceRoll(actor, 100, true);
        if (actor.collision == AttackObject::kHitContact) {
            ++actor.counters[kChoice];
        }
        if (actor.counters[kChoice] < actor.counters[kStep]) {
            break;
        }
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 10 && actor.spirit >= 400) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 10 && actor.counters[kAttack] <= 20 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 20 && actor.counters[kAttack] <= 25 && actor.spirit >= 400) {
            actor.skill_commands = 512;
            break;
        }
        if (actor.counters[kAttack] >= 25 && actor.counters[kAttack] <= 30 && actor.spirit >= 400) {
            actor.skill_commands = 1024;
            break;
        }
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 35 &&
            actor.spirit >= 400 && dx < 180) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 35 && actor.counters[kAttack] <= 40 &&
            actor.spirit >= 400 && dx < 280) {
            actor.skill_commands = 64;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
            case 201:
            case 202:
            case 203:
            case 205:
                actor.input.buttons[5] = 2;
                break;
            case 204:
                if (dx < 540) {
                    actor.input.buttons[5] = 2;
                }
                break;
            case 206:
                if (dx > 320) {
                    actor.input.buttons[5] = 2;
                }
                break;
            }
        }
        break;
    case 402:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 10 && actor.spirit >= 400) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 10 && actor.counters[kAttack] <= 20 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 20 && actor.counters[kAttack] <= 25 && actor.spirit >= 400) {
            actor.skill_commands = 512;
            break;
        }
        if (actor.counters[kAttack] >= 25 && actor.counters[kAttack] <= 30 && actor.spirit >= 400) {
            actor.skill_commands = 1024;
            break;
        }
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 35 &&
            actor.spirit >= 400 && dx < 180) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 35 && actor.counters[kAttack] <= 40 &&
            actor.spirit >= 400 && dx < 280) {
            actor.skill_commands = 64;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
            case 201:
            case 202:
            case 203:
            case 205:
                actor.input.buttons[5] = 2;
                break;
            case 204:
                if (dx < 540) {
                    actor.input.buttons[5] = 2;
                }
                break;
            case 206:
                if (dx > 320) {
                    actor.input.buttons[5] = 2;
                }
                break;
            }
        }
        break;
    case 404:
    case 405:
    case 406:
        AliceRoll(actor, 100, true);
        if (actor.collision == AttackObject::kHitContact) {
            ++actor.counters[kChoice];
        }
        if (actor.counters[kChoice] < actor.counters[kStep]) {
            break;
        }
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 10 && actor.spirit >= 600) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 10 && actor.counters[kAttack] <= 20 && actor.spirit >= 600) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 20 && actor.counters[kAttack] <= 25 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 25 && actor.counters[kAttack] <= 30 && actor.spirit >= 400) {
            actor.skill_commands = 512;
            break;
        }
        if (actor.counters[kAttack] >= 25 && actor.counters[kAttack] <= 30 && actor.spirit >= 400) {
            actor.skill_commands = 1024;
            break;
        }
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 35 &&
            actor.spirit >= 400 && dx < 180) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 35 && actor.counters[kAttack] <= 40 &&
            actor.spirit >= 400 && dx < 280) {
            actor.skill_commands = 64;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
            case 201:
            case 202:
            case 203:
            case 205:
                actor.input.buttons[5] = 2;
                break;
            case 204:
                if (dx < 540) {
                    actor.input.buttons[5] = 2;
                }
                break;
            case 206:
                if (dx > 320) {
                    actor.input.buttons[5] = 2;
                }
                break;
            }
        }
        break;
    case 410:
    case 411:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 10 && actor.spirit >= 400 &&
            dy < 150) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 10 && actor.counters[kAttack] <= 15 && actor.spirit >= 600) {
            actor.skill_commands = 8192;
            break;
        }
        if (actor.counters[kAttack] >= 15 && actor.counters[kAttack] <= 20 && actor.spirit >= 600) {
            actor.skill_commands = 16384;
            break;
        }
        if (actor.counters[kAttack] >= 98 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
            case 201:
            case 202:
            case 203:
            case 205:
                actor.input.buttons[5] = 2;
                break;
            case 204:
                if (dx < 540) {
                    actor.input.buttons[5] = 2;
                }
                break;
            case 206:
                if (dx > 320) {
                    actor.input.buttons[5] = 2;
                }
                break;
            }
        }
        break;
    case 414:
    case 415:
    case 416:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 5 && actor.spirit >= 600 &&
            dy < 150) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 5 && actor.counters[kAttack] <= 10 && actor.spirit >= 600 &&
            dy < 150) {
            actor.skill_commands = 4;
        }
        break;
    }

    if (!actor.counters[kMovement]) {
        AliceSelect(actor, dx, dy);
    }
    ApplyMovement<kDolls>(actor, dx, dy);
}

} // namespace cpu

void Alice::CpuInput() {
    cpu::DecideAlice(*this);
}
