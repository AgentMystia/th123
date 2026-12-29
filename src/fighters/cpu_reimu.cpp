#include "fighters/cpu_attack.h"
#include "fighters/reimu.h"
#include "fighters/story_input.h"

#include <cstdlib>

namespace cpu {

__forceinline void ReimuDash(CharacterEx& actor, float dx, float dy) {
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
        return;
    }
    if (dx >= 400 && dx <= 600 && dy < 80 && RandomRange(1000) < 50) {
        actor.input.horizontal = actor.direction;
        actor.input.buttons[1] = 2;
        return;
    }
    if (dx >= 200 && dx <= 350 && dy < 150 && RandomRange(1000) < 50) {
        actor.input.horizontal = actor.direction;
        actor.input.buttons[2] = 2;
    }
}

__forceinline bool ReimuGroundSpell(CharacterEx& actor, float dx, float dy,
                                    bool target_airborne) {
    if (dx < 280 && actor.cards > 0 && RandomRange(1000) < 10 && actor.hand[0].id == 206) {
        actor.input.buttons[5] = 2;
        return true;
    }
    if (dx > 240 && actor.cards > 0 && RandomRange(1000) < 10 && actor.hand[0].id == 210) {
        actor.input.buttons[5] = 2;
        return true;
    }
    if (dx > 240 && actor.cards > 0 && RandomRange(1000) < 10 && actor.hand[0].id == 201) {
        actor.input.buttons[5] = 2;
        return true;
    }
    if (dx > 180 && actor.cards > 0 && RandomRange(1000) < 20 && actor.hand[0].id == 200 &&
        (!target_airborne || dy < 150)) {
        actor.input.buttons[5] = 2;
        return true;
    }
    if (dx > 320 && actor.cards > 0 && RandomRange(1000) < 10 && actor.hand[0].id == 208) {
        actor.input.buttons[5] = 2;
        return true;
    }
    return false;
}

__forceinline void ReimuGround(CharacterEx& actor, float dx, float dy) {
    if (dx <= 90) {
        if (RandomRange(1000) < 75) {
            actor.input.buttons[0] = 2;
            actor.input.vertical = 0;
            actor.input.horizontal = 0;
            return;
        }
        if (RandomRange(1000) < 10 && actor.skill_levels[7] == 0 && actor.spirit <= 800) {
            actor.skill_commands = 8192;
            return;
        }
        if (actor.cards > 0 && RandomRange(1000) < 10 && actor.hand[0].id == 214) {
            actor.input.buttons[5] = 2;
            return;
        }
    }
    if (RandomRange(1000) < 75 && dx < 350 && dx > 120) {
        actor.counters[kMovement] = kRunningAttack;
        actor.counters[kTimer] = static_cast<short>(10 + RandomRange(20));
        return;
    }
    if (ReimuGroundSpell(actor, dx, dy, false)) {
        return;
    }
    if (dx <= 240 && dx >= 90) {
        if (RandomRange(1000) < 20 && actor.spirit >= 600) {
            actor.skill_commands = 8192;
            return;
        }
        if (RandomRange(1000) < 20 && actor.spirit >= 600) {
            actor.skill_commands = 16384;
            return;
        }
        if (RandomRange(1000) < 100) {
            actor.input.buttons[0] = 2;
            actor.input.vertical = 0;
            actor.input.horizontal = 0;
            return;
        }
        if (RandomRange(1000) < 125) {
            actor.input.buttons[0] = 2;
            actor.input.vertical = 1;
            actor.input.horizontal = 0;
            return;
        }
        if (RandomRange(1000) < 50) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            return;
        }
    }
    if (dx <= 180 && dx >= 120 && RandomRange(1000) <= 50) {
        actor.input.buttons[0] = 2;
        actor.input.horizontal = actor.direction;
        actor.input.vertical = 1;
        return;
    }
    if (dx < 520 && dx > 180) {
        if (RandomRange(1000) <= 10 && actor.spirit >= 400) {
            actor.skill_commands = 32;
            return;
        }
        if (RandomRange(1000) <= 10 && actor.spirit >= 400) {
            actor.skill_commands = 64;
            return;
        }
    }
    if (actor.counters[kRoll] <= actor.spirit) {
        if (dx >= 120 && RandomRange(1000) <= 5) {
            actor.input.buttons[1] = 2;
            actor.input.vertical = 1;
            actor.input.horizontal = 0;
            return;
        }
        if (dx >= 180) {
            if (RandomRange(1000) <= 10) {
                actor.input.buttons[1] = 2;
                actor.input.vertical = 0;
                actor.input.horizontal = 0;
                return;
            }
            if (dx >= 240 && RandomRange(1000) <= 5) {
                actor.input.buttons[2] = 2;
                actor.input.vertical = 0;
                actor.input.horizontal = 0;
                return;
            }
        }
    }
}

__forceinline bool ReimuSkillPair(CharacterEx& actor) {
    if (RandomRange(1000) <= 5 && actor.spirit >= 600) {
        actor.skill_commands = 32;
        return true;
    }
    if (RandomRange(1000) <= 5 && actor.spirit >= 600) {
        actor.skill_commands = 64;
        return true;
    }
    return false;
}

__forceinline void ReimuFromBelow(CharacterEx& actor, float dx, float dy) {
    if (dx < 520 && dx > 240 && ReimuSkillPair(actor)) {
        return;
    }
    if (ReimuGroundSpell(actor, dx, dy, true)) {
        return;
    }
    if (dx <= 90 && dy < 80 && RandomRange(1000) < 5 && actor.skill_levels[7] == 0) {
        actor.skill_commands = 8192;
        return;
    }
    if (dx <= 150 && dy > 250 && RandomRange(1000) < 5 && actor.skill_levels[7] == 0) {
        actor.skill_commands = 16384;
        return;
    }
    if (RandomRange(1000) < 75 && dx < 350 && dx > 120 && dy < 75) {
        actor.counters[kMovement] = kRunningAttack;
        actor.counters[kTimer] = static_cast<short>(10 + RandomRange(20));
        return;
    }
    if (dx <= 240 && dx >= 150) {
        if (RandomRange(1000) < 10 && actor.spirit >= 600) {
            actor.skill_commands = 8192;
            return;
        }
        if (RandomRange(1000) < 20 && dy < 100) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            return;
        }
    }
    if (dx <= 200 && dx >= 100 && dy > 50 && dy < 150 && RandomRange(1000) < 10) {
        actor.input.buttons[0] = 2;
        actor.input.horizontal = actor.direction;
        actor.input.vertical = 1;
        return;
    }
    if (actor.counters[kRoll] <= actor.spirit) {
        if (dx > 480 && RandomRange(1000) < 10 && actor.spirit >= 600) {
            actor.skill_commands = 8192;
            return;
        }
        if (dx <= 150 && RandomRange(1000) <= 5) {
            actor.input.buttons[2] = 2;
            actor.input.vertical = 1;
            actor.input.horizontal = 0;
        }
    }
}

// The target's height changes both the minimum range for card 200
// and the reach of the downward attack.
__forceinline void ReimuAir(CharacterEx& actor, float dx, float dy, bool target_airborne) {
    if (dx > 240 && dy < 100 && actor.cards > 0 && RandomRange(1000) < 10 &&
        actor.hand[0].id == 201) {
        actor.input.buttons[5] = 2;
        return;
    }
    if (dx > (target_airborne ? 120 : 180) && actor.cards > 0 && RandomRange(1000) < 20 &&
        actor.hand[0].id == 200 && dy < 150) {
        actor.input.buttons[5] = 2;
        return;
    }
    if (dx > 320 && actor.cards > 0 && RandomRange(1000) < 10 && actor.hand[0].id == 208) {
        actor.input.buttons[5] = 2;
        return;
    }
    if (target_airborne) {
        if (RandomRange(1000) < 10 && actor.spirit >= 600) {
            actor.skill_commands = 8192;
            return;
        }
        if (RandomRange(1000) < 10 && actor.spirit >= 600) {
            actor.skill_commands = 16384;
            return;
        }
    } else if (dx < 520 && dx > 180 && ReimuSkillPair(actor)) {
        return;
    }
    if (dx <= 120 * (1 + (actor.speed.x > 0)) &&
        dy < 100 + 150 * (actor.position.y < actor.opponent->position.y && actor.speed.y > 0) &&
        RandomRange(1000) < 50) {
        actor.input.buttons[0] = 2;
        actor.input.vertical = 0;
        actor.input.horizontal = 0;
        return;
    }
    if (dx <= 180 + 120 * (actor.speed.x > 0) &&
        dy < 50 * ((target_airborne ? 2 : 3) +
                   (actor.speed.y < 0 && actor.position.y > actor.opponent->position.y)) &&
        RandomRange(1000) < 75) {
        actor.input.buttons[0] = 2;
        actor.input.vertical = 1;
        actor.input.horizontal = 0;
        return;
    }
    if (target_airborne && dx <= 210 && dx >= 90 && dy < 100 &&
        actor.position.y < actor.opponent->position.y && RandomRange(1000) < 75) {
        actor.input.buttons[0] = 2;
        actor.input.horizontal = actor.direction;
        actor.input.vertical = 0;
        return;
    }
    if (target_airborne || actor.counters[kRoll] <= actor.spirit) {
        AirShots(actor, dx, dy, target_airborne, false);
    }
}

__forceinline void ReimuAI(CharacterEx& actor, float dx, float dy) {
    if (!actor.counters[kChoice]) {
        actor.counters[kChoice] = static_cast<short>(RandomRange(100));
    }
    if (!FacingOpponent(actor) ||
        (actor.opponent->action > 95 && actor.opponent->action < 140)) {
        return;
    }
    if (actor.position.y == 0) {
        if (actor.opponent->position.y == 0) {
            ReimuGround(actor, dx, dy);
        } else {
            ReimuFromBelow(actor, dx, dy);
        }
    } else if (actor.opponent->position.y == 0) {
        ReimuAir(actor, dx, dy, false);
    } else {
        ReimuAir(actor, dx, dy, true);
    }
}

__forceinline void DecideReimu(CharacterEx& actor) {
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
        ReimuDash(actor, dx, dy);
        break;
    case 300:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 10 && actor.counters[kAttack] <= 90) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 90) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
        }
        break;
    case 301:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 65) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 65 && actor.counters[kAttack] <= 80 && actor.spirit >= 400) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 80 && actor.counters[kAttack] <= 95 &&
            actor.spirit >= 400 && actor.opponent->position.y == 0) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
        }
        break;
    case 302:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 30 && actor.spirit >= 300) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 50 && actor.spirit >= 400) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.skill_levels[7] == 0 && actor.collision == AttackObject::kHitContact &&
            actor.counters[kAttack] >= 60 && actor.counters[kAttack] <= 95 &&
            actor.spirit >= 200 && ((actor.direction == 1 &&
                                    actor.position.x > 880) || (actor.direction == -1 &&
                                    actor.position.x < 300))) {
            actor.skill_commands = 512;
            break;
        }
        if (actor.counters[kAttack] >= 60 && actor.counters[kAttack] <= 65 &&
            actor.spirit >= 200 && actor.opponent->position.y == 0) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 65 && actor.counters[kAttack] <= 75 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 75 && actor.counters[kAttack] <= 76 && actor.spirit >= 400) {
            actor.skill_commands = 8192;
            break;
        }
        if (actor.counters[kAttack] >= 77 && actor.counters[kAttack] <= 78 && actor.spirit >= 400) {
            actor.skill_commands = 16384;
            break;
        }
        if (actor.counters[kAttack] >= 79 && actor.counters[kAttack] <= 81 &&
            actor.spirit >= 400 && actor.collision != AttackObject::kHitContact) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.skill_levels[5] >= 1 && actor.counters[kAttack] >= 82 &&
            actor.counters[kAttack] <= 84 && actor.spirit >= 400 &&
            actor.collision != AttackObject::kHitContact) {
            actor.skill_commands = 64;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            // The separate card labels and fallthroughs reproduce the
            // original jump table. In particular, a failed check for
            // 206 continues through 209 to the unconditional 210.
            switch (actor.hand[0].id) {
            case 200:
                actor.input.buttons[5] = 2;
                break;
            case 201:
                actor.input.buttons[5] = 2;
                break;
            case 202:
                actor.input.buttons[5] = 2;
                break;
            case 204:
                if (actor.collision == AttackObject::kHitContact && ((actor.direction == 1 &&
                    actor.position.x > 880) || (actor.direction == -1 && actor.position.x < 300))) {
                    actor.input.buttons[5] = 2;
                    break;
                }
                // Fall through.
            case 205:
                actor.input.buttons[5] = 2;
                break;
            case 206:
                if (actor.collision == AttackObject::kHitContact && ((actor.direction == 1 &&
                    actor.position.x > 880) || (actor.direction == -1 && actor.position.x < 300))) {
                    actor.input.buttons[5] = 2;
                    break;
                }
                // Fall through.
            case 209:
                if (actor.collision == AttackObject::kHitContact && ((actor.direction == 1 &&
                    actor.position.x > 880) || (actor.direction == -1 && actor.position.x < 300))) {
                    actor.input.buttons[5] = 2;
                    break;
                }
                // Fall through.
            case 210:
                actor.input.buttons[5] = 2;
                break;
            case 212:
                actor.input.buttons[5] = 2;
                break;
            case 214:
                if (actor.collision == AttackObject::kHitContact && ((actor.direction == 1 &&
                    actor.position.x > 980) || (actor.direction == -1 && actor.position.x < 200))) {
                    actor.input.buttons[5] = 2;
                    break;
                }
            }
        }
        break;
    case 303:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 65) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 65 && actor.counters[kAttack] <= 80 && actor.spirit >= 400) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 80 && actor.counters[kAttack] <= 95 &&
            actor.spirit >= 400 && actor.opponent->position.y == 0) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
            case 201:
                actor.input.buttons[5] = 2;
                break;
            case 209:
                if (actor.collision == AttackObject::kHitContact && ((actor.direction == 1 &&
                    actor.position.x > 880) || (actor.direction == -1 && actor.position.x < 300))) {
                    actor.input.buttons[5] = 2;
                    break;
                }
                // Fall through.
            case 214:
                if (actor.collision == AttackObject::kHitContact && ((actor.direction == 1 &&
                    actor.position.x > 980) || (actor.direction == -1 && actor.position.x < 200))) {
                    actor.input.buttons[5] = 2;
                    break;
                }
            }
        }
        break;
    case 304:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 65 && actor.counters[kAttack] <= 75 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 75 && actor.counters[kAttack] <= 80 && actor.spirit >= 400) {
            actor.skill_commands = 8192;
            break;
        }
        if (actor.counters[kAttack] >= 80 && actor.counters[kAttack] <= 85 && actor.spirit >= 400) {
            actor.skill_commands = 16384;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
                actor.input.buttons[5] = 2;
                break;
            case 201:
                actor.input.buttons[5] = 2;
                break;
            case 208:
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
            actor.skill_commands = 8192;
            break;
        }
        if (actor.counters[kAttack] >= 80 && actor.counters[kAttack] <= 85 && actor.spirit >= 400) {
            actor.skill_commands = 16384;
            break;
        }
        if (actor.counters[kAttack] >= 85 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 214:
                if (actor.collision == AttackObject::kHitContact) {
                    actor.input.buttons[5] = 2;
                    break;
                }
            }
        }
        break;
    case 306:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 15 &&
            actor.opponent->position.y > actor.position.y) {
            actor.input.buttons[0] = 1;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 15 && actor.counters[kAttack] <= 25 && actor.spirit >= 300) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = -static_cast<short>(Atan2(
                actor.opponent->position.y - actor.position.y,
                (actor.opponent->position.x - actor.position.x) * actor.direction)) >= 30;
            break;
        }
        if (actor.counters[kAttack] >= 25 && actor.counters[kAttack] <= 30 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 40 && actor.spirit >= 400) {
            actor.skill_commands = 8192;
            break;
        }
        if (actor.counters[kAttack] >= 40 && actor.counters[kAttack] <= 45 && actor.spirit >= 400) {
            actor.skill_commands = 16384;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 208:
                actor.input.buttons[5] = 2;
                break;
            }
        }
        break;
    case 307:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 30 && actor.spirit >= 300) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = -static_cast<short>(Atan2(
                actor.opponent->position.y - actor.position.y,
                (actor.opponent->position.x - actor.position.x) * actor.direction)) >= 30;
            break;
        }
        if (actor.counters[kAttack] >= 35 && actor.counters[kAttack] <= 40 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 40 && actor.counters[kAttack] <= 42 && actor.spirit >= 400) {
            actor.skill_commands = 8192;
            break;
        }
        if (actor.counters[kAttack] >= 42 && actor.counters[kAttack] <= 44 && actor.spirit >= 400) {
            actor.skill_commands = 16384;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 208:
                actor.input.buttons[5] = 2;
                break;
            }
        }
        break;
    case 308:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 25 && actor.spirit >= 300) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = -static_cast<short>(Atan2(
                actor.opponent->position.y - actor.position.y,
                (actor.opponent->position.x - actor.position.x) * actor.direction)) >= 20;
            break;
        }
        if (actor.counters[kAttack] >= 25 && actor.counters[kAttack] <= 35 && actor.spirit >= 300) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 40 && actor.counters[kAttack] <= 45 && actor.spirit >= 400) {
            actor.skill_commands = 8192;
            break;
        }
        if (actor.counters[kAttack] >= 45 && actor.counters[kAttack] <= 50 && actor.spirit >= 400) {
            actor.skill_commands = 16384;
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
        if (actor.counters[kAttack] >= 50 && actor.counters[kAttack] <= 75) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 75 && actor.counters[kAttack] <= 80 && actor.spirit >= 400) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 80 && actor.counters[kAttack] <= 85 &&
            actor.spirit >= 400 && actor.opponent->position.y == 0) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
        }
        break;
    case 400:
    case 401:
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
            actor.skill_commands = 8192;
            break;
        }
        if (actor.counters[kAttack] >= 25 && actor.counters[kAttack] <= 30 && actor.spirit >= 400) {
            actor.skill_commands = 16384;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
                actor.input.buttons[5] = 2;
                break;
            case 201:
                actor.input.buttons[5] = 2;
                break;
            case 209:
                if (actor.collision == AttackObject::kHitContact && dx < 300) {
                    actor.input.buttons[5] = 2;
                    break;
                }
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
            actor.skill_commands = 8192;
            break;
        }
        if (actor.counters[kAttack] >= 25 && actor.counters[kAttack] <= 30 && actor.spirit >= 400) {
            actor.skill_commands = 16384;
        }
        break;
    case 404:
    case 405:
    case 406:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 5 && actor.spirit >= 400) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 5 && actor.counters[kAttack] <= 20 && actor.spirit >= 400 &&
            dy < 150) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 20 && actor.counters[kAttack] <= 25 && actor.spirit >= 400) {
            actor.skill_commands = 8192;
            break;
        }
        if (actor.counters[kAttack] >= 25 && actor.counters[kAttack] <= 30 && actor.spirit >= 400) {
            actor.skill_commands = 16384;
            break;
        }
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 32 &&
            actor.spirit >= 400 && dy < 100) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 32 && actor.counters[kAttack] <= 34 &&
            actor.spirit >= 400 && dy < 100) {
            actor.skill_commands = 64;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
                actor.input.buttons[5] = 2;
                break;
            case 201:
                actor.input.buttons[5] = 2;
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
        if (actor.counters[kAttack] >= 10 && actor.counters[kAttack] <= 15 && actor.spirit >= 400) {
            actor.skill_commands = 8192;
            break;
        }
        if (actor.counters[kAttack] >= 15 && actor.counters[kAttack] <= 20 && actor.spirit >= 400) {
            actor.skill_commands = 16384;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
                actor.input.buttons[5] = 2;
                break;
            case 208:
                actor.input.buttons[5] = 2;
                break;
            }
        }
        break;
    case 414:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 15 && actor.spirit >= 600 &&
            dy < 150) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 20 && actor.counters[kAttack] <= 25 && actor.spirit >= 600) {
            actor.skill_commands = 8192;
            break;
        }
        if (actor.counters[kAttack] >= 25 && actor.counters[kAttack] <= 30 && actor.spirit >= 600) {
            actor.skill_commands = 16384;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
                actor.input.buttons[5] = 2;
                break;
            case 208:
                actor.input.buttons[5] = 2;
                break;
            }
        }
        break;
    case 416:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 20 && actor.counters[kAttack] <= 25 && actor.spirit >= 600) {
            actor.skill_commands = 8192;
            break;
        }
        if (actor.counters[kAttack] >= 25 && actor.counters[kAttack] <= 30 && actor.spirit >= 600) {
            actor.skill_commands = 16384;
        }
        break;
    }

    if (!actor.counters[kMovement]) {
        ReimuAI(actor, dx, dy);
    }
    ApplyMovement<kStandard>(actor, dx, dy);
}

} // namespace cpu

void Reimu::CpuInput() {
    cpu::DecideReimu(*this);
}
