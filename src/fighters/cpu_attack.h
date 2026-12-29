#pragma once

#include "core/math.h"
#include "fighters/cpu_movement.h"

namespace cpu {

__forceinline bool FacingOpponent(const CharacterEx& actor) {
    return (actor.position.x > actor.opponent->position.x && actor.direction == -1) ||
           (actor.position.x < actor.opponent->position.x && actor.direction == 1);
}

__forceinline void DashAttack(CharacterEx& actor, float dx, float dy) {
    if (!actor.counters[kAttack]) {
        actor.counters[kAttack] = 100;
        if (dx >= 700) {
            actor.counters[kAttack] = static_cast<short>(RandomRange(100) + 1);
        }
    }
    if (!FacingOpponent(actor) || actor.counters[kAttack] < 50) {
        return;
    }
    if (dx < 220 && RandomRange(1000) < 85 && dy < 50) {
        actor.input.horizontal = actor.direction;
        actor.input.buttons[0] = 2;
    } else if (dx >= 150 && dx <= 300 && dy < 50 && RandomRange(1000) < 50) {
        actor.input.horizontal = actor.direction;
        actor.input.buttons[1] = 2;
    } else if (dx >= 250 && dx <= 300 && dy > 50 && dy < 150 && RandomRange(1000) < 50) {
        actor.input.horizontal = actor.direction;
        actor.input.buttons[2] = 2;
    }
}

// A connected attack keeps the first nonzero roll for its cancel checks.
__forceinline void RollOnContact(CharacterEx& actor) {
    if (actor.collision == AttackObject::kNoContact) {
        actor.counters[kAttack] = 0;
    } else if (actor.collision != AttackObject::kParried && !actor.counters[kAttack]) {
        actor.counters[kAttack] = static_cast<short>(RandomRange(100));
    }
}

__forceinline bool NearBoundary(const CharacterEx& actor, float right, float left) {
    return (actor.position.x > right && actor.direction == 1) ||
           (actor.position.x < left && actor.direction == -1);
}

__forceinline bool TryGroundSpell(CharacterEx& actor, float dx, float dy) {
    if (actor.cards <= 0) {
        return false;
    }
    // The order matters. Each eligible distance consumes a new roll,
    // even when the top card has a different ID.
    if (dx < 300 && RandomRange(1000) < 5 && actor.hand[0].id == 200) {
        actor.input.buttons[5] = 2;
        return true;
    }
    if (dx < 150 && RandomRange(1000) < 5 && actor.hand[0].id == 201) {
        actor.input.buttons[5] = 2;
        return true;
    }
    if (dx > 200 && RandomRange(1000) < 3 && actor.hand[0].id == 202) {
        actor.input.buttons[5] = 2;
        return true;
    }
    if (dx > 150 && dy < 150 && RandomRange(1000) < 5 && actor.hand[0].id == 205) {
        actor.input.buttons[5] = 2;
        return true;
    }
    if (dx < 150 && RandomRange(1000) < 2 && actor.hand[0].id == 211) {
        actor.input.buttons[5] = 2;
        return true;
    }
    if (dx > 150 && dy < 200 && RandomRange(1000) < 5 && actor.hand[0].id == 212) {
        actor.input.buttons[5] = 2;
        return true;
    }
    return false;
}

__forceinline void Press(CharacterEx& actor, int button, int horizontal, int vertical) {
    actor.input.buttons[button] = 2;
    actor.input.horizontal = horizontal;
    actor.input.vertical = vertical;
}

__forceinline void AttackFromBelow(CharacterEx& actor, float dx, float dy, bool wind_skills) {
    if (dx < 520 && dx > 240 && dy < 250 && RandomRange(1000) <= 2 && actor.spirit >= 600) {
        actor.skill_commands = 64;
    } else if (wind_skills && dx > 320 && RandomRange(1000) <= 2 && actor.spirit >= 400) {
        actor.skill_commands = 512;
    } else if (TryGroundSpell(actor, dx, dy)) {
        return;
    } else if (RandomRange(1000) < 75 && dx < 200 && dx > 120 && dy < 75) {
        actor.counters[kMovement] = kRunningAttack;
        actor.counters[kTimer] = static_cast<short>(RandomRange(20) + 10);
    } else if (actor.counters[kRoll] <= actor.spirit) {
        if (RandomRange(1000) < 10 && actor.spirit >= 600 && dy < 200 && dx < 450) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
        } else if (RandomRange(1000) < 10 && actor.spirit >= 600 && dy < 200 && dx < 450) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
        }
    }
}

__forceinline bool TryAirSpell(CharacterEx& actor, float dx, float dy) {
    if (actor.cards <= 0) {
        return false;
    }
    if (dx < 150 && RandomRange(1000) < 2 && actor.hand[0].id == 211) {
        actor.input.buttons[5] = 2;
        return true;
    }
    if (dx > 150 && dy < 200 && RandomRange(1000) < 5 && actor.hand[0].id == 212) {
        actor.input.buttons[5] = 2;
        return true;
    }
    return false;
}

// These rolls are independent. A later C input can replace the direction
// selected for B without clearing the earlier button press.
__forceinline void AirShots(CharacterEx& actor, float dx, float dy, bool target_airborne,
                            bool forward_shot = true) {
    if (dx > 120 + 180 * (dy < 200) && RandomRange(1000) < 50) {
        actor.input.buttons[1] = 2;
        actor.input.vertical = -static_cast<short>(Atan2(
            actor.opponent->position.y - actor.position.y,
            (actor.opponent->position.x - actor.position.x) * actor.direction)) >= 30;
        actor.input.horizontal = 0;
    }
    if (dx > 250 && dy < 200 && RandomRange(1000) < 20) {
        actor.input.buttons[2] = 2;
        actor.input.vertical = 0;
        actor.input.horizontal = 0;
    }
    if (forward_shot && target_airborne && dx > 150 && dx < 500 && dy < 100 &&
        RandomRange(1000) < 20) {
        actor.input.buttons[2] = 2;
        actor.input.vertical = 0;
        actor.input.horizontal = actor.direction;
    }
    if (dx < 300 && dy > 200 && actor.position.y > actor.opponent->position.y &&
        RandomRange(1000) < 25) {
        actor.input.buttons[2] = 2;
        actor.input.vertical = target_airborne ? 0 : 1;
        actor.input.horizontal = 0;
    }
}

// With no movement queued the two heights select one of four plans.
// The air-to-air plan can attempt a forward strike after its downward
// strike fails, then tries shots without the usual spirit roll.
__forceinline void SelectAttack(CharacterEx& actor, float dx, float dy, bool wind_skills) {
    if (!actor.counters[kChoice]) {
        actor.counters[kChoice] = static_cast<short>(RandomRange(100));
    }
    if (!FacingOpponent(actor) ||
        (actor.opponent->action > 95 && actor.opponent->action < 140)) {
        return;
    }
    if (actor.position.y == 0) {
        if (actor.opponent->position.y == 0) {
            if (dx <= 90) {
                if (RandomRange(1000) < 70) {
                    actor.input.buttons[0] = 2;
                    actor.input.horizontal = 0;
                    actor.input.vertical = 0;
                    return;
                } else if (RandomRange(1000) < 70) {
                    actor.input.buttons[0] = 2;
                    actor.input.horizontal = 0;
                    actor.input.vertical = 1;
                    return;
                }
            }
            if (RandomRange(1000) < 75 && dx < 350 && dx > 120) {
                actor.counters[kMovement] = kRunningAttack;
                actor.counters[kTimer] = static_cast<short>(RandomRange(20) + 10);
                return;
            }
            if (TryGroundSpell(actor, dx, dy)) {
                return;
            }
            if (dx <= 180) {
                if (dx >= 90 && RandomRange(1000) < 50) {
                    actor.input.buttons[0] = 2;
                    actor.input.horizontal = 0;
                    actor.input.vertical = 0;
                    return;
                } else if (dx >= 120 && RandomRange(1000) <= 50) {
                    actor.input.buttons[0] = 2;
                    actor.input.horizontal = actor.direction;
                    actor.input.vertical = 1;
                    return;
                }
            }
            if (dx <= 250 && dx >= 90 && RandomRange(1000) <= 50) {
                actor.input.buttons[0] = 2;
                actor.input.horizontal = actor.direction;
                actor.input.vertical = 0;
                return;
            }
            if (dx < 640 && dx > 350 && RandomRange(1000) <= 5 && actor.spirit >= 400) {
                actor.skill_commands = 32;
                return;
            }
            if (dx > 90 && RandomRange(1000) <= 15 && actor.spirit >= 400) {
                actor.skill_commands = 2;
                return;
            }
            if (wind_skills && dx > 320 && RandomRange(1000) <= 20 && actor.spirit >= 400) {
                actor.skill_commands = 1024;
                return;
            }
            if (actor.counters[kRoll] <= actor.spirit) {
                if (dx >= 120 && RandomRange(1000) <= 5) {
                    actor.input.buttons[1] = 2;
                    actor.input.horizontal = 0;
                    actor.input.vertical = 1;
                    return;
                }
                if (dx >= 180) {
                    if (RandomRange(1000) <= 10) {
                        actor.input.buttons[1] = 2;
                        actor.input.horizontal = 0;
                        actor.input.vertical = 0;
                        return;
                    }
                    if (dx >= 240) {
                        if (RandomRange(1000) <= 5) {
                            actor.input.buttons[2] = 2;
                            actor.input.horizontal = 0;
                            actor.input.vertical = 0;
                            return;
                        }
                    } else if (RandomRange(1000) <= 5) {
                        actor.input.buttons[2] = 2;
                        actor.input.horizontal = 0;
                        actor.input.vertical = 1;
                        return;
                    }
                    if (dx <= 600) {
                        if (RandomRange(1000) <= 5) {
                            actor.input.buttons[2] = 2;
                            actor.input.horizontal = actor.direction;
                            actor.input.vertical = 0;
                        }
                    }
                }
            }
        } else {
            AttackFromBelow(actor, dx, dy, wind_skills);
        }
    } else if (actor.opponent->position.y == 0) {
        if (TryAirSpell(actor, dx, dy)) {
            return;
        }
        if (dx < 450 && dx > 90 && RandomRange(1000) <= 5 && actor.spirit >= 600) {
            actor.skill_commands = 64;
            return;
        }
        if (dx < 450 && actor.position.y > actor.opponent->position.y &&
            RandomRange(1000) <= 7 && actor.spirit >= 800) {
            actor.skill_commands = 2;
            return;
        }
        if (dx <= 120 * (1 + (actor.speed.x > 0)) &&
            dy < 100 + 150 * (actor.position.y < actor.opponent->position.y && actor.speed.y > 0) &&
            RandomRange(1000) < 50) {
            Press(actor, 0, 0, 0);
            return;
        }
        if (dx <= 180 && actor.position.y > actor.opponent->position.y &&
            RandomRange(1000) < 75) {
            Press(actor, 0, 0, 1);
            return;
        }
        if (actor.counters[kRoll] <= actor.spirit) {
            AirShots(actor, dx, dy, false);
        }
    } else {
        if (TryAirSpell(actor, dx, dy)) {
            return;
        }
        if (dx <= 120 * (1 + (actor.speed.x > 0)) &&
            dy < 100 + 150 * (actor.position.y < actor.opponent->position.y && actor.speed.y > 0) &&
            RandomRange(1000) < 50) {
            Press(actor, 0, 0, 0);
            return;
        }
        if (dx <= 180 && actor.position.y > actor.opponent->position.y &&
            dy > 60 && RandomRange(1000) < 75) {
            Press(actor, 0, 0, 1);
            return;
        }
        if (dx <= 280 && dx >= 90 && dy < 100 &&
            actor.position.y < actor.opponent->position.y && RandomRange(1000) < 75) {
            Press(actor, 0, actor.direction, 0);
            return;
        }
        AirShots(actor, dx, dy, true);
    }
}

} // namespace cpu
