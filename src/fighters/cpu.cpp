#include "fighters/cpu_attack.h"

#include "fighters/aya.h"
#include "fighters/iku.h"
#include "fighters/komachi.h"
#include "fighters/patchouli.h"
#include "fighters/remilia.h"
#include "fighters/sakuya.h"
#include "fighters/story_input.h"
#include "fighters/suika.h"
#include "fighters/tenshi.h"
#include "fighters/udonge.h"
#include "fighters/youmu.h"
#include "fighters/yukari.h"
#include "fighters/yuyuko.h"

#include <cstdlib>

namespace cpu {

// Eleven fighters share the same plan. Aya checks two extra skills.
// Keeping the option constant at each call lets VC8 fold the other
// eleven entry points together.
__forceinline void Decide(CharacterEx& actor, bool wind_skills) {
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
    // Cancel windows overlap. The first successful check consumes
    // this action's choice, then both movement and attack planning run.
    switch (actor.action) {
    case Character::kDashForward:
        DashAttack(actor, dx, dy);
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
            actor.input.vertical = 1;
        }
        break;
    case 301:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 20 && actor.counters[kAttack] <= 65) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 65 && actor.counters[kAttack] <= 85 && actor.spirit >= 400) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 85 && actor.counters[kAttack] <= 95 && actor.spirit >= 400 &&
            actor.opponent->position.y == 0) {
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
        if (actor.counters[kAttack] >= 50 && actor.counters[kAttack] <= 60 && actor.spirit >= 400) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 60 && actor.counters[kAttack] <= 65 && actor.spirit >= 200 &&
            actor.opponent->position.y == 0) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 65 && actor.counters[kAttack] <= 75 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 75 && actor.counters[kAttack] <= 85 && actor.spirit >= 400 &&
            actor.collision != AttackObject::kHitContact) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
                if (NearBoundary(actor, 960, 300) &&
                    actor.collision == AttackObject::kHitContact) {
                    actor.input.buttons[5] = 2;
                    break;
                }
                // Fall through. Cards 200 and 201 can also trigger by the rule for 202.
            case 201:
                if (NearBoundary(actor, 960, 300)) {
                    actor.input.buttons[5] = 2;
                    break;
                }
                // Fall through.
            case 202:
                actor.input.buttons[5] = 2;
                break;
            case 205:
                if (NearBoundary(actor, 860, 400) &&
                    actor.collision == AttackObject::kHitContact) {
                    actor.input.buttons[5] = 2;
                    break;
                }
                // Fall through.
            case 212:
                if (NearBoundary(actor, 860, 400) && actor.collision == AttackObject::kHitContact) {
                    actor.input.buttons[5] = 2;
                    break;
                }
            }
        }
        break;
    case 303:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 30 && dx < 80) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 50) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 50 && actor.counters[kAttack] <= 75) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 1;
        }
        break;
    case 304:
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
        if (actor.counters[kAttack] >= 50 && actor.counters[kAttack] <= 60 && actor.spirit >= 400) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 60 && actor.counters[kAttack] <= 65 && actor.spirit >= 200 &&
            actor.opponent->position.y == 0) {
            actor.input.buttons[1] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 65 && actor.counters[kAttack] <= 75 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 75 && actor.counters[kAttack] <= 85 && actor.spirit >= 400 &&
            actor.collision != AttackObject::kHitContact) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
            case 201:
            case 202:
                actor.input.buttons[5] = 2;
                break;
            case 205:
            case 212:
                if (actor.collision == AttackObject::kHitContact) {
                    actor.input.buttons[5] = 2;
                    break;
                }
            }
        }
        break;
    case 305:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 65 && actor.counters[kAttack] <= 75 && actor.spirit >= 400) {
            actor.skill_commands = 2;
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
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 35 &&
            actor.spirit >= 400 && dy < 80) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 35 && actor.counters[kAttack] <= 40 && actor.spirit >= 400 &&
            dy > 100 && actor.position.y > actor.opponent->position.y) {
            actor.skill_commands = 64;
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
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 40 && actor.spirit >= 300) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = -static_cast<short>(Atan2(
                actor.opponent->position.y - actor.position.y,
                (actor.opponent->position.x - actor.position.x) * actor.direction)) >= 30;
            break;
        }
        if (actor.counters[kAttack] >= 40 && actor.counters[kAttack] <= 45 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 45 && actor.counters[kAttack] <= 55 && actor.spirit >= 400 &&
            actor.collision == AttackObject::kHitContact) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 211:
                if (actor.collision == AttackObject::kHitContact) {
                    actor.input.buttons[5] = 2;
                    break;
                }
            case 212:
                if (actor.collision == AttackObject::kHitContact) {
                    actor.input.buttons[5] = 2;
                    break;
                }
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
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            if (actor.hand[0].id == 211 && actor.collision == AttackObject::kHitContact) {
                actor.input.buttons[5] = 2;
            }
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
        if (actor.counters[kAttack] >= 50 && actor.counters[kAttack] <= 65) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 65 && actor.counters[kAttack] <= 80) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 80 && actor.counters[kAttack] <= 90 && actor.spirit >= 400) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 90 && actor.counters[kAttack] <= 95 && actor.spirit >= 400 &&
            actor.opponent->position.y == 0) {
            actor.input.buttons[0] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
        }
        break;
    case 322:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 50 && actor.counters[kAttack] <= 75 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 75 && actor.counters[kAttack] <= 85 && actor.spirit >= 400 &&
            actor.collision != AttackObject::kHitContact) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
                if (NearBoundary(actor, 960, 300) &&
                    actor.collision == AttackObject::kHitContact) {
                    actor.input.buttons[5] = 2;
                    break;
                }
                // Fall through. Cards 200 and 201 can also trigger by the rule for 202.
            case 201:
                if (NearBoundary(actor, 960, 300)) {
                    actor.input.buttons[5] = 2;
                    break;
                }
                // Fall through.
            case 202:
                actor.input.buttons[5] = 2;
                break;
            case 205:
                if (NearBoundary(actor, 860, 400) &&
                    actor.collision == AttackObject::kHitContact) {
                    actor.input.buttons[5] = 2;
                    break;
                }
                // Fall through.
            case 212:
                if (NearBoundary(actor, 860, 400) && actor.collision == AttackObject::kHitContact) {
                    actor.input.buttons[5] = 2;
                    break;
                }
            }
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
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 202:
                actor.input.buttons[5] = 2;
                break;
            case 205:
                if (dy < 150) {
                    actor.input.buttons[5] = 2;
                    break;
                }
                // Fall through.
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
        if (actor.counters[kAttack] >= 10 && actor.counters[kAttack] <= 20 && actor.spirit >= 400) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 20 && actor.counters[kAttack] <= 30 && actor.spirit >= 400 &&
            dx < 450 && dy < 100) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 45 && actor.spirit >= 400) {
            actor.skill_commands = 2;
        }
        break;
    case 404:
    case 405:
    case 406:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 0 && actor.counters[kAttack] <= 10 && actor.spirit >= 400 &&
            dx < 500 && dy < 100) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = actor.direction;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 10 && actor.counters[kAttack] <= 20 && actor.spirit >= 400 &&
            dy < 100 && actor.position.y > actor.opponent->position.y) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 1;
            break;
        }
        if (actor.counters[kAttack] >= 20 && actor.counters[kAttack] <= 30 && actor.spirit >= 400) {
            actor.input.buttons[2] = 2;
            actor.input.horizontal = 0;
            actor.input.vertical = 0;
            break;
        }
        if (actor.counters[kAttack] >= 30 && actor.counters[kAttack] <= 40 && actor.spirit >= 400 &&
            dy > 100 && actor.position.y > actor.opponent->position.y) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            if (actor.hand[0].id == 211) {
                actor.input.buttons[5] = 2;
            }
        }
        break;
    case 410:
    case 412:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 50 && actor.counters[kAttack] <= 75 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 75 && actor.counters[kAttack] <= 80 && actor.spirit >= 400 &&
            actor.collision != AttackObject::kHitContact) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 200:
                if (NearBoundary(actor, 960, 300)) {
                    actor.input.buttons[5] = 2;
                    break;
                }
                // Fall through. Cards 200 and 201 can also trigger by the rule for 202.
            case 201:
                if (NearBoundary(actor, 960, 300)) {
                    actor.input.buttons[5] = 2;
                    break;
                }
                // Fall through.
            case 202:
                actor.input.buttons[5] = 2;
                break;
            case 205:
                actor.input.buttons[5] = 2;
                break;
            case 212:
                if (NearBoundary(actor, 860, 400) && actor.collision == AttackObject::kHitContact) {
                    actor.input.buttons[5] = 2;
                    break;
                }
            }
        }
        break;
    case 414:
    case 415:
    case 416:
        RollOnContact(actor);
        if (actor.counters[kAttack] >= 40 && actor.counters[kAttack] <= 45 && actor.spirit >= 400) {
            actor.skill_commands = 2;
            break;
        }
        if (actor.counters[kAttack] >= 45 && actor.counters[kAttack] <= 55 && actor.spirit >= 400 &&
            actor.collision == AttackObject::kHitContact) {
            actor.skill_commands = 32;
            break;
        }
        if (actor.counters[kAttack] >= 95 && actor.counters[kAttack] <= 100 && actor.cards > 0) {
            switch (actor.hand[0].id) {
            case 211:
                actor.input.buttons[5] = 2;
                break;
            case 212:
                if (dy < 150) {
                    actor.input.buttons[5] = 2;
                    break;
                }
            }
        }
        break;
    default:
        break;
    }

    if (!actor.counters[kMovement]) {
        SelectAttack(actor, dx, dy, wind_skills);
    }
    ApplyMovement<kStandard>(actor, dx, dy);
}

} // namespace cpu

void Sakuya::CpuInput() {
    cpu::Decide(*this, false);
}

void Patchouli::CpuInput() {
    cpu::Decide(*this, false);
}

void Youmu::CpuInput() {
    cpu::Decide(*this, false);
}

void Remilia::CpuInput() {
    cpu::Decide(*this, false);
}

void Yuyuko::CpuInput() {
    cpu::Decide(*this, false);
}

void Yukari::CpuInput() {
    cpu::Decide(*this, false);
}

void Suika::CpuInput() {
    cpu::Decide(*this, false);
}

void Udonge::CpuInput() {
    cpu::Decide(*this, false);
}

void Komachi::CpuInput() {
    cpu::Decide(*this, false);
}

void Iku::CpuInput() {
    cpu::Decide(*this, false);
}

void Tenshi::CpuInput() {
    cpu::Decide(*this, false);
}

void Aya::CpuInput() {
    cpu::Decide(*this, true);
}
