#include "fighters/cpu_attack.h"
#include "fighters/chirno.h"
#include "fighters/marisa.h"
#include "fighters/meirin.h"
#include "fighters/sanae.h"
#include "fighters/story_input.h"
#include "fighters/suwako.h"
#include "fighters/utsuho.h"

#include <cstdlib>

namespace cpu {

__forceinline void MarisaDash(CharacterEx& actor, float dx, float dy) {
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
    if (dx >= 200 && dx <= 500 && dy < 80 && RandomRange(1000) < 50) {
        actor.input.horizontal = actor.direction;
        actor.input.buttons[1] = 2;
        return;
    }
    if (dx <= 350 && dy < 150 && RandomRange(1000) < 50) {
        actor.input.horizontal = actor.direction;
        actor.input.buttons[2] = 2;
    }
}

__forceinline bool TryRangedCard(CharacterEx& actor, float dx, float dy, float height) {
    if (dx > 150) {
        if (dy < height && RandomRange(1000) < 5 && actor.hand[0].id == 208) {
            actor.input.buttons[5] = 2;
            return true;
        }
        if (dy < height && RandomRange(1000) < 5 && actor.hand[0].id == 211) {
            actor.input.buttons[5] = 2;
            return true;
        }
    }
    return false;
}

__forceinline bool TryMarisaCard(CharacterEx& actor, float dx, float dy, bool target_airborne) {
    if (actor.cards <= 0) {
        return false;
    }
    if (dx > 200 && RandomRange(1000) < 5 && actor.hand[0].id == 200 &&
        (!target_airborne || dy < 200)) {
        actor.input.buttons[5] = 2;
        return true;
    }
    if (dx > 100 && RandomRange(1000) < (target_airborne ? 10u : 5u) && actor.hand[0].id == 201 &&
        (!target_airborne || dy > 50)) {
        actor.input.buttons[5] = 2;
        return true;
    }
    if (!target_airborne && dx < 700 && RandomRange(1000) < 3 && actor.hand[0].id == 205) {
        actor.input.buttons[5] = 2;
        return true;
    }
    if (dx < 150) {
        if (target_airborne && dy < 600 && RandomRange(1000) < 5 && actor.hand[0].id == 206) {
            actor.input.buttons[5] = 2;
            return true;
        }
        if (RandomRange(1000) < 2 && actor.hand[0].id == 207) {
            actor.input.buttons[5] = 2;
            return true;
        }
    }
    return TryRangedCard(actor, dx, dy, 200);
}

__forceinline void MarisaRun(CharacterEx& actor) {
    actor.counters[kMovement] = kRunningAttack;
    actor.counters[kTimer] = static_cast<short>(RandomRange(20) + 10);
}

__forceinline void MarisaGround(CharacterEx& actor, float dx, float dy) {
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
        if (actor.cards > 0 && RandomRange(1000) < 10 && actor.hand[0].id == 206) {
            actor.input.buttons[5] = 2;
            return;
        }
    }
    // All three intervals select movement 100. Each attempt draws
    // before testing the range, so combining the tests changes the RNG.
    if (RandomRange(1000) < 50 && dx < 250 && dx > 120) {
        MarisaRun(actor);
    } else if (RandomRange(1000) < 50 && dx < 400 && dx > 250) {
        MarisaRun(actor);
    } else if (RandomRange(1000) < 50 && dx < 300 && dx > 200) {
        MarisaRun(actor);
    } else {
        if (TryMarisaCard(actor, dx, dy, false)) {
            return;
        }
        if (dx <= 150 && RandomRange(1000) < 50) {
            actor.input.buttons[0] = 2;
            actor.input.vertical = 0;
            actor.input.horizontal = 0;
            return;
        }
        if (dx <= 200 && dx >= 90 && RandomRange(1000) < 70) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 1;
            return;
        }
        if (dx <= 180 && dx >= 60 && RandomRange(1000) <= 50) {
            actor.input.buttons[0] = 2;
            actor.input.vertical = 1;
            actor.input.horizontal = 0;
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
        if (actor.counters[kRoll] > actor.spirit) {
            return;
        }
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
            if (dx <= 300 && RandomRange(1000) <= 5) {
                actor.input.buttons[2] = 2;
                actor.input.vertical = 1;
                actor.input.horizontal = 0;
                return;
            }
            if (dx >= 400 && RandomRange(1000) <= 5) {
                actor.input.buttons[2] = 2;
                actor.input.horizontal = actor.direction;
                actor.input.vertical = 0;
            }
        }
    }
}

__forceinline void MarisaAntiAir(CharacterEx& actor, float dx, float dy) {
    if (TryMarisaCard(actor, dx, dy, true)) {
        return;
    }
    if (dx <= 90 && dy < 80 && RandomRange(1000) < 5 && actor.skill_levels[5] == 0) {
        actor.skill_commands = 8192;
        return;
    }
    if (dx <= 300 && dy > 100 && dy < 500 && RandomRange(1000) < 5 && actor.skill_levels[5] == 0) {
        actor.skill_commands = 16384;
        return;
    }
    if (RandomRange(1000) < 75 && dx < 350 && dx > 120 && dy < 100) {
        MarisaRun(actor);
        return;
    }
    if (actor.counters[kRoll] > actor.spirit) {
        return;
    }
    if (dx > 280) {
        if (dy > 200 && RandomRange(1000) < 10 && actor.spirit >= 600) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            return;
        }
        if (dy < 200 && RandomRange(1000) < 10 && actor.spirit >= 600) {
            actor.input.buttons[1] = 2;
            actor.input.vertical = 0;
            actor.input.horizontal = 0;
            return;
        }
    }
    if (dx <= 150 && dy < 200 && RandomRange(1000) <= 5) {
        actor.input.buttons[2] = 2;
        actor.input.vertical = 1;
        actor.input.horizontal = 0;
    }
}

__forceinline void MarisaAir(CharacterEx& actor, float dx, float dy, bool target_airborne) {
    if (actor.cards > 0) {
        if (dx < 150 && RandomRange(1000) < 2 && actor.hand[0].id == 207) {
            actor.input.buttons[5] = 2;
            return;
        }
        if (TryRangedCard(actor, dx, dy, 150)) {
            return;
        }
    }
    if (dx < 520 && dx > 180 && dy < 50 && RandomRange(1000) <= 5 && actor.spirit >= 600) {
        actor.skill_commands = 32;
        return;
    }
    if (dx < 200 && dx > (target_airborne ? 50 : 150) && dy > 150 &&
        RandomRange(1000) <= 5 && actor.spirit >= 600) {
        actor.skill_commands = 0x20000000;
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
    if (target_airborne && dx <= 210 && dx >= 90 && dy < 80 && RandomRange(1000) < 75) {
        actor.input.buttons[0] = 2;
        actor.input.horizontal = actor.direction;
        actor.input.vertical = 0;
        return;
    }
    if (target_airborne || actor.counters[kRoll] <= actor.spirit) {
        AirShots(actor, dx, dy, target_airborne, false);
    }
}

__forceinline void MarisaSelect(CharacterEx& actor, float dx, float dy) {
    if (!actor.counters[kChoice]) {
        actor.counters[kChoice] = static_cast<short>(RandomRange(100));
    }
    if (!FacingOpponent(actor) ||
        (actor.opponent->action > 95 && actor.opponent->action < 140)) {
        return;
    }
    if (actor.position.y == 0) {
        if (actor.opponent->position.y == 0) {
            MarisaGround(actor, dx, dy);
        } else {
            MarisaAntiAir(actor, dx, dy);
        }
    } else if (actor.opponent->position.y == 0) {
        MarisaAir(actor, dx, dy, false);
    } else {
        MarisaAir(actor, dx, dy, true);
    }
}

// The two additional cases make this a 103-entry lookup. Keeping the
// two dispatchers distinct also keeps out-of-range inputs inactive for
// fighters whose movement table stops at ID 100.
__forceinline void ApplyDashMovement(CharacterEx& actor, float dx, float dy) {
    switch (actor.counters[kMovement]) {
    case kIdle:
        ChooseMovement<kDashShots>(actor, dx, dy);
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
    case kRunningB:
        RunAtOpponent(actor, dx, 1);
        break;
    case kRunningC:
        RunAtOpponent(actor, dx, 2);
        break;
    }
}

__forceinline void DecideMarisa(CharacterEx& actor) {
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
        MarisaDash(actor, dx, dy);
        break;
    case 300:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 10 && actor.counters[kAttack] <= 90) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 90 && actor.counters[kAttack] <= 95) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 95) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
        }
        break;
    case 301:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 35) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 35 && actor.counters[kAttack] <= 65) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 1;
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
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 25 &&
            actor.skill_levels[5] == 0 && actor.collision != AttackObject::kHitContact &&
            actor.spirit >= 200 && dx < 200) {
            actor.skill_commands = 512;
            break;
        }
        if (actor.counters[kAttack] >= 25 && actor.counters[kAttack] <= 50 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 50 && actor.counters[kAttack] <= 75 && actor.spirit >= 400) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 75 && actor.counters[kAttack] <= 85 && actor.spirit >= 400) {
            actor.skill_commands = 0x20000000;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 205:
                actor.input.buttons[5] = 2;
                break;
            case 206:
                actor.input.buttons[5] = 2;
                break;
            case 207:
                actor.input.buttons[5] = 2;
                break;
            case 211:
                actor.input.buttons[5] = 2;
                break;
            }
        }
        break;
    case 303:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 35) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 35 && actor.counters[kAttack] <= 60) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 65 && actor.counters[kAttack] <= 75 && actor.spirit >= 400) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 75 && actor.counters[kAttack] <= 95 &&
            actor.spirit >= 400 && actor.opponent->position.y == 0) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 205:
                if (actor.collision == AttackObject::kHitContact) {
                    actor.input.buttons[5] = 2;
                    break;
                }
            }
        }
        break;
    case 304:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 55 && actor.spirit >= 400) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 55 && actor.counters[kAttack] <= 65 &&
            actor.spirit >= 400 && actor.opponent->position.y == 0) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 65 && actor.counters[kAttack] <= 75 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 75 && actor.counters[kAttack] <= 80 && actor.spirit >= 400) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 80 && actor.counters[kAttack] <= 85 && actor.spirit >= 400) {
            actor.skill_commands = 0x20000000;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 205:
                actor.input.buttons[5] = 2;
                break;
            case 206:
                actor.input.buttons[5] = 2;
                break;
            case 208:
                actor.input.buttons[5] = 2;
                break;
            case 211:
                actor.input.buttons[5] = 2;
                break;
            }
        }
        break;
    case 305:
        RollOnContact(actor);
        if (actor.collision == AttackObject::kHitContact && dx < 90 &&
            actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 65 && actor.spirit >= 400) {
            actor.skill_commands = 1024;
            break;
        }
        if (actor.counters[kAttack] >= 65 && actor.counters[kAttack] <= 75 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 75 && actor.counters[kAttack] <= 80 && actor.spirit >= 400) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 85 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 205:
                actor.input.buttons[5] = 2;
                break;
            case 206:
                actor.input.buttons[5] = 2;
                break;
            case 208:
                actor.input.buttons[5] = 2;
                break;
            case 211:
                actor.input.buttons[5] = 2;
                break;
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
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 40 && actor.counters[kAttack] <= 45 && actor.spirit >= 300) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = -static_cast<short>(Atan2(
                actor.opponent->position.y - actor.position.y,
                (actor.opponent->position.x - actor.position.x) * actor.direction)) >= 50;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 205:
                if (actor.collision == AttackObject::kHitContact) {
                    actor.input.buttons[5] = 2;
                    break;
                }
            }
        }
        break;
    case 307:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 15 && actor.spirit >= 300) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = -static_cast<short>(Atan2(
                actor.opponent->position.y - actor.position.y,
                (actor.opponent->position.x - actor.position.x) * actor.direction)) >= 30;
            break;
        }
        if (actor.counters[kAttack] >= 15 && actor.counters[kAttack] <= 40 && actor.spirit >= 400) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 40 && actor.counters[kAttack] <= 50 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 50 && actor.counters[kAttack] <= 65 && actor.spirit >= 400) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 205:
                if (actor.collision == AttackObject::kHitContact) {
                    actor.input.buttons[5] = 2;
                    break;
                }
            }
        }
        break;
    case 308:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 35 && actor.spirit >= 500) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = -static_cast<short>(Atan2(
                actor.opponent->position.y - actor.position.y,
                (actor.opponent->position.x - actor.position.x) * actor.direction)) >= 20;
            break;
        }
        if (actor.counters[kAttack] >= 35 && actor.counters[kAttack] <= 45 && actor.spirit >= 600) {
            actor.skill_commands = 0x20000000;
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
        if (actor.counters[kAttack] >= 50 && actor.counters[kAttack] <= 55) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 55 && actor.counters[kAttack] <= 70) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 70 && actor.counters[kAttack] <= 75 && actor.spirit >= 800) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 75 && actor.counters[kAttack] <= 80 && actor.spirit >= 600) {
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
    case 322:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 50 && actor.counters[kAttack] <= 75 && actor.spirit >= 600) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 75 && actor.counters[kAttack] <= 85 &&
            actor.spirit >= 400 && actor.collision != AttackObject::kHitContact) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
                actor.input.buttons[5] = 2;
                break;
            case 202:
                actor.input.buttons[5] = 2;
                break;
            case 205:
                actor.input.buttons[5] = 2;
                break;
            case 206:
                actor.input.buttons[5] = 2;
                break;
            case 208:
                actor.input.buttons[5] = 2;
                break;
            case 211:
                actor.input.buttons[5] = 2;
                break;
            }
        }
        break;
    case 400:
    case 401:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 10 && actor.spirit >= 400) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 10 && actor.counters[kAttack] <= 15 && actor.spirit >= 600) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 15 && actor.counters[kAttack] <= 20 && actor.spirit >= 600) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 25 && actor.counters[kAttack] <= 35 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
                actor.input.buttons[5] = 2;
                break;
            case 205:
                if (dx < 500 && dy < 100) {
                    actor.input.buttons[5] = 2;
                    break;
                }
                // Fall through.
            case 208:
                actor.input.buttons[5] = 2;
                break;
            case 211:
                actor.input.buttons[5] = 2;
                break;
            }
        }
        break;
    case 402:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 10 && actor.spirit >= 400) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 10 && actor.counters[kAttack] <= 15 && actor.spirit >= 600) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 15 && actor.counters[kAttack] <= 20 && actor.spirit >= 600) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 20 && actor.counters[kAttack] <= 30 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 35 && actor.spirit >= 600) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 35 && actor.counters[kAttack] <= 40 && actor.spirit >= 600) {
            actor.skill_commands = 0x20000000;
        }
        break;
    case 404:
    case 405:
    case 406:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 15 && actor.spirit >= 400) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 15 && actor.counters[kAttack] <= 25 &&
            actor.spirit >= 400 && dy < 150) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 35 &&
            actor.spirit >= 600 && dy < 100) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 35 && actor.counters[kAttack] <= 50 &&
            actor.spirit >= 800 && dy > 100 && actor.opponent->position.y < 50) {
            actor.skill_commands = 0x20000000;
        }
        break;
    case 410:
    case 411:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 15 && actor.counters[kAttack] <= 25 &&
            actor.spirit >= 400 && dy < 150) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 35 &&
            actor.spirit >= 600 && dy < 100) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 35 && actor.counters[kAttack] <= 50 &&
            actor.spirit >= 800 && dy > 100 && actor.opponent->position.y < 50) {
            actor.skill_commands = 0x20000000;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
                actor.input.buttons[5] = 2;
                break;
            case 205:
                if (dx < 500 && dy < 100) {
                    actor.input.buttons[5] = 2;
                    break;
                }
                // Fall through.
            case 208:
                actor.input.buttons[5] = 2;
                break;
            case 211:
                actor.input.buttons[5] = 2;
                break;
            }
        }
        break;
    case 414:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 15 && actor.counters[kAttack] <= 25 &&
            actor.spirit >= 400 && dy < 150) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 35 &&
            actor.spirit >= 600 && dy < 100) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 207:
                actor.input.buttons[5] = 2;
                break;
            }
        }
        break;
    case 416:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 20 && actor.counters[kAttack] <= 25 &&
            actor.spirit >= 600 && actor.opponent->position.y < 50) {
            actor.skill_commands = 0x20000000;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 207:
                actor.input.buttons[5] = 2;
                break;
            }
        }
        break;
    }

    if (!actor.counters[kMovement]) {
        MarisaSelect(actor, dx, dy);
    }
    ApplyDashMovement(actor, dx, dy);
}

} // namespace cpu

void Marisa::CpuInput() {
    cpu::DecideMarisa(*this);
}

void Chirno::CpuInput() {
    cpu::DecideMarisa(*this);
}

void Meirin::CpuInput() {
    cpu::DecideMarisa(*this);
}

void Sanae::CpuInput() {
    cpu::DecideMarisa(*this);
}

void Suwako::CpuInput() {
    cpu::DecideMarisa(*this);
}

void Utsuho::CpuInput() {
    cpu::DecideMarisa(*this);
}
