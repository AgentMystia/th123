#include "fighters/reimu.h"
#include "fighters/input_actions.h"

using namespace fighter_input;

namespace {

// Skill card 106 marks its effect active before the card is consumed.
// The corresponding 421 commands set the flag after the action starts.
__forceinline bool TryCard106(Reimu& p, short lock) {
    if (p.skill_106_active) return false;
    RecordSkill(p, 2);
    p.skill_106_active = true;
    p.UseFourColumnSkill();
    p.StartSkill(545, lock);
    return true;
}

__forceinline bool Try421(Reimu& p, short lock, short base, bool ground) {
    if (ground && p.skill_levels[10] >= 1 && TrySkill(p, lock, 2, base + 10)) return true;
    if (!p.skill_106_active && p.skill_levels[6] >= 1 && TrySkill(p, lock, 2, base + 5)) {
        p.skill_106_active = true;
        return true;
    }
    return DefaultSkill(p, 2) && TrySkill(p, lock, 2, base);
}

__forceinline bool Try236(Reimu& p, short lock, short base, bool ground) {
    if (p.skill_levels[8] >= 1 && TrySkill(p, lock, 0, base + 10)) return true;
    if (p.skill_levels[4] >= 1 && TrySkill(p, lock, 0, base + 5)) return true;
    return (ground || DefaultSkill(p, 0)) && TrySkill(p, lock, 0, base, ground ? 500 : 502);
}

__forceinline bool CanShootB(CharacterEx& p, short lock, short id) {
    return lock <= p.ActionLock(id) && p.spirit >= Character::kOrbCapacity;
}

__forceinline void ResolveReimuShots(Reimu& p, short lock) {
    if (AttackPressed(p, 1)) {
        if (p.IsGrounded()) {
            if (p.action == Character::kDashForward && !p.input.vertical && Forward(p) &&
                lock <= p.ActionLock(408)) {
                Attack(p, 408);
                return;
            }
            if (CanCancelAction(p)) {
                if (Down(p) && Forward(p) && CanShootB(p, lock, 402)) {
                    Attack(p, 402);
                    return;
                }
                if (Down(p) && CanShootB(p, lock, 402)) {
                    Attack(p, 402);
                    return;
                }
                if (!p.input.vertical && Forward(p) && CanShootB(p, lock, 401)) {
                    Attack(p, 401);
                    return;
                }
                if (CanShootB(p, lock, 400) && CanCancelAction(p)) {
                    Attack(p, 400);
                    return;
                }
            }
        } else if (CanCancelAction(p)) {
            if (Down(p) && CanShootB(p, lock, 406)) {
                Attack(p, 406);
                return;
            }
            if (CanShootB(p, lock, 404) && CanCancelAction(p)) {
                Attack(p, 404);
                return;
            }
        }
    }

    if (AttackPressed(p, 2)) {
        if (p.IsGrounded()) {
            if (p.action == Character::kDashForward && !p.input.vertical && Forward(p) &&
                lock <= p.ActionLock(418)) {
                Attack(p, 418);
                return;
            }
            if (p.spirit >= Character::kOrbCapacity && CanCancelAction(p)) {
                if (Down(p) && Forward(p) && lock <= p.ActionLock(412)) {
                    Attack(p, 412);
                    return;
                }
                if (Down(p) && lock <= p.ActionLock(412)) {
                    Attack(p, 412);
                    return;
                }
                if (!p.input.vertical && Forward(p) && lock <= p.ActionLock(410)) {
                    Attack(p, 410);
                    return;
                }
                if (lock <= p.ActionLock(410) && CanCancelAction(p)) {
                    Attack(p, 410);
                    return;
                }
            }
        } else if (p.spirit >= Character::kOrbCapacity && CanCancelAction(p)) {
            if (Down(p) && lock <= p.ActionLock(416)) {
                Attack(p, 416);
                return;
            }
            if (lock <= p.ActionLock(414) && CanCancelAction(p)) {
                Attack(p, 414);
                return;
            }
        }
    }
}

} // namespace

void Reimu::HandleInput() {
    const short lock = pattern->move_lock;
    if (!BeginInput(*this, lock)) return;

    if (!timer_524) {
        if (IsGrounded()) {
            if (CardPressed(*this)) {
                if (TrySystemCard(lock)) return;
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 100: PlaySkill(*this, lock, 0, 500); return;
                    case 101: PlaySkill(*this, lock, 1, 520); return;
                    case 102: PlaySkill(*this, lock, 2, 540); return;
                    case 103: PlaySkill(*this, lock, 3, 560); return;
                    case 104: PlaySkill(*this, lock, 0, 505); return;
                    case 105: PlaySkill(*this, lock, 1, 525); return;
                    case 106:
                        if (TryCard106(*this, lock)) return;
                        break;
                    case 107: PlaySkill(*this, lock, 3, 565); return;
                    case 108: PlaySkill(*this, lock, 0, 510); return;
                    case 109: PlaySkill(*this, lock, 1, 530); return;
                    case 110: PlaySkill(*this, lock, 2, 550); return;
                    case 111: PlaySkill(*this, lock, 3, 570); return;
                    }
                }
                if (CanPlaySpell(*this, lock)) {
                    // On the ground even an unrecognized spell clears the input history.
                    ResetInputHistory();
                    switch (hand[0].id) {
                    case 200: StartSpell(600, lock); return;
                    case 201: StartSpell(601, lock); return;
                    case 204: StartSpell(604, lock); return;
                    case 206: StartSpell(606, lock); return;
                    case 207: StartSpell(607, lock); return;
                    case 208: StartSpell(608, lock); return;
                    case 209: StartSpell(609, lock); return;
                    case 210: StartSpell(610, lock); return;
                    case 214: StartSpell(614, lock); return;
                    case 219: StartSpell(619, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k421C) && Try421(*this, lock, 541, true)) return;
                if ((skill_commands & k421B) && Try421(*this, lock, 540, true)) return;
                if ((skill_commands & k623C) && TryVariants(*this, lock, 3, 561)) return;
                if ((skill_commands & k623B) && TryVariants(*this, lock, 3, 560)) return;
                if ((skill_commands & k214C) && TryVariants(*this, lock, 1, 521)) return;
                if ((skill_commands & k214B) && TryVariants(*this, lock, 1, 520)) return;
                if ((skill_commands & k236C) && Try236(*this, lock, 501, true)) return;
                if ((skill_commands & k236B) && Try236(*this, lock, 500, true)) return;
            }
        } else {
            if (CardPressed(*this)) {
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 100: PlaySkill(*this, lock, 0, 502); return;
                    case 101: PlaySkill(*this, lock, 1, 522); return;
                    case 102: PlaySkill(*this, lock, 2, 540); return;
                    case 104: PlaySkill(*this, lock, 0, 507); return;
                    case 105: PlaySkill(*this, lock, 1, 527); return;
                    case 106:
                        if (TryCard106(*this, lock)) return;
                        break;
                    case 108: PlaySkill(*this, lock, 0, 512); return;
                    case 111: PlaySkill(*this, lock, 3, 572); return;
                    }
                }
                if (CanPlaySpell(*this, lock)) {
                    switch (hand[0].id) {
                    case 200: StartSpell(650, lock); return;
                    case 201: StartSpell(651, lock); return;
                    case 207: StartSpell(657, lock); return;
                    case 208: StartSpell(658, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k421C) && Try421(*this, lock, 541, false)) return;
                if ((skill_commands & k421B) && Try421(*this, lock, 540, false)) return;
                if ((skill_commands & k623C) && skill_levels[11] >= 1 &&
                    TrySkill(*this, lock, 3, 573)) return;
                if ((skill_commands & k623B) && skill_levels[11] >= 1 &&
                    TrySkill(*this, lock, 3, 572)) return;
                if (skill_commands & k214C) {
                    if (skill_levels[5] >= 1 && TrySkill(*this, lock, 1, 528)) return;
                    if (DefaultSkill(*this, 1) && TrySkill(*this, lock, 1, 523)) return;
                }
                if (skill_commands & k214B) {
                    if (skill_levels[5] >= 1 && TrySkill(*this, lock, 1, 527)) return;
                    if (DefaultSkill(*this, 1) && TrySkill(*this, lock, 1, 522)) return;
                }
                if ((skill_commands & k236C) && Try236(*this, lock, 503, false)) return;
                if ((skill_commands & k236B) && Try236(*this, lock, 502, false)) return;
            }
        }
    }
    if (TryStrikes(*this, lock, 120.0, 322, kRepeatBack | kRequireAttack)) return;
    ResolveReimuShots(*this, lock);
}
