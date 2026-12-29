#include "fighters/marisa.h"
#include "fighters/input_actions.h"

using namespace fighter_input;

namespace {

__forceinline bool IsCharged(const Marisa& p) {
    return p.unknown_890[1] > 0 && p.unknown_890[0] != 50;
}

// B starts the ordinary action first and then checks the state it leaves.
// C checks the same counters before requesting a single action.
__forceinline void FireB(Marisa& p, short normal, short charged) {
    p.rotation.z = 0;
    p.SetAction(normal);
    if (IsCharged(p)) p.SetAction(charged);
    p.ResetInputBuffer();
}

__forceinline void FireC(Marisa& p, short normal, short charged) {
    p.rotation.z = 0;
    if (IsCharged(p)) p.SetAction(charged);
    else p.SetAction(normal);
    p.ResetInputBuffer();
}

__forceinline bool TryMarisaB(Marisa& p, short lock) {
    if (!AttackPressed(p, 1)) return false;
    if (p.IsGrounded()) {
        if (p.action == Character::kDashForward && !p.input.vertical && Forward(p)) {
            Attack(p, 408);
            return true;
        }
        if (CanCancelAction(p)) {
            if (Down(p) && Forward(p) && CanShoot(p, lock, 402)) {
                FireB(p, 402, 421);
                return true;
            }
            if (Down(p) && CanShoot(p, lock, 402)) {
                FireB(p, 402, 421);
                return true;
            }
            if (!p.input.vertical && Forward(p) && CanShoot(p, lock, 401)) {
                FireB(p, 401, 420);
                return true;
            }
            if (CanShoot(p, lock, 400) && CanCancelAction(p)) {
                FireB(p, 400, 420);
                return true;
            }
        }
    } else if (CanCancelAction(p)) {
        if (Down(p) && CanShoot(p, lock, 406)) {
            FireB(p, 406, 422);
            return true;
        }
        if (CanShoot(p, lock, 404) && CanCancelAction(p)) {
            FireB(p, 404, 422);
            return true;
        }
    }
    return false;
}

__forceinline void ResolveMarisaC(Marisa& p, short lock) {
    if (!AttackPressed(p, 2)) return;
    if (p.IsGrounded()) {
        if (p.action == Character::kDashForward && !p.input.vertical && Forward(p)) {
            Attack(p, 418);
            return;
        }
        if (!CanCancelAction(p)) return;
        if (Down(p) && Forward(p) && CanShoot(p, lock, 412)) {
            FireC(p, 412, 431);
            return;
        }
        if (Down(p) && CanShoot(p, lock, 412)) {
            FireC(p, 412, 431);
            return;
        }
        if (!p.input.vertical && Forward(p) && CanShoot(p, lock, 411)) {
            FireC(p, 411, 430);
            return;
        }
        if (CanShoot(p, lock, 410) && CanCancelAction(p)) FireC(p, 410, 430);
    } else {
        if (CanCancelAction(p)) {
            if (p.input.vertical <= 0 && Forward(p) && CanShoot(p, lock, 415)) {
                FireC(p, 415, 432);
                return;
            }
            if (p.input.vertical > 0 && CanShoot(p, lock, 416)) {
                FireC(p, 416, 432);
                return;
            }
        }
        if (CanShoot(p, lock, 414) && CanCancelAction(p)) FireC(p, 414, 432);
    }
}

} // namespace

void Marisa::HandleInput() {
    const short lock = pattern->move_lock;
    if (!BeginInput(*this, lock)) return;

    if (!timer_524) {
        if (IsGrounded()) {
            if (CardPressed(*this)) {
                if (TrySystemCard(lock)) return;
                if (TryGroundSkillCard(*this, lock)) return;
                if (CanPlaySpell(*this, lock)) {
                    switch (hand[0].id) {
                    case 200: StartSpell(600, lock); return;
                    case 201: StartSpell(601, lock); return;
                    case 202: StartSpell(602, lock); return;
                    case 203: StartSpell(603, lock); return;
                    case 204: StartSpell(604, lock); return;
                    case 205: StartSpell(605, lock); return;
                    case 206: StartSpell(606, lock); return;
                    case 207: StartSpell(607, lock); return;
                    case 208: StartSpell(608, lock); return;
                    case 209: StartSpell(609, lock); return;
                    case 210: StartSpell(610, lock); return;
                    case 211: StartSpell(611, lock); return;
                    case 212: StartSpell(612, lock); return;
                    case 213: StartSpell(613, lock); return;
                    case 214: StartSpell(614, lock); return;
                    case 215:
                        if (!unknown_8a8) {
                            StartSpell(615, lock);
                            return;
                        }
                        break;
                    case 216: StartSpell(616, lock); return;
                    case 217: StartSpell(617, lock); return;
                    case 218: StartSpell(618, lock); return;
                    case 219: StartSpell(619, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k623C) && TryVariants(*this, lock, 1, 521)) return;
                if ((skill_commands & k623B) && TryVariants(*this, lock, 1, 520)) return;
                if ((skill_commands & k236C) && TryVariants(*this, lock, 3, 561)) return;
                if ((skill_commands & k236B) && TryVariants(*this, lock, 3, 560)) return;
                if (skill_commands & k214C) {
                    if (skill_levels[8] >= 1 && TrySkill(*this, lock, 0, 511)) return;
                    if (skill_levels[4] >= 1 && TrySkill(*this, lock, 0, 506)) return;
                    if (TrySkill(*this, lock, 0, 500)) return;
                }
                if ((skill_commands & k214B) && TryVariants(*this, lock, 0, 500)) return;
                if ((skill_commands & k2N2C) && TryVariants(*this, lock, 2, 541)) return;
                if ((skill_commands & k2N2B) && TryVariants(*this, lock, 2, 540)) return;
            }
        } else {
            if (CardPressed(*this)) {
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 100: PlaySkill(*this, lock, 0, 500); return;
                    case 102: PlaySkill(*this, lock, 2, 542); return;
                    case 103: PlaySkill(*this, lock, 3, 562); return;
                    case 104: PlaySkill(*this, lock, 0, 505); return;
                    case 106:
                        if (skill_levels[6] >= 1) {
                            PlaySkill(*this, lock, 2, 547);
                            return;
                        }
                        break;
                    case 107: PlaySkill(*this, lock, 3, 567); return;
                    case 108: PlaySkill(*this, lock, 0, 512); return;
                    case 110:
                        if (skill_levels[10] >= 1) {
                            PlaySkill(*this, lock, 2, 552);
                            return;
                        }
                        break;
                    case 111: PlaySkill(*this, lock, 3, 572); return;
                    }
                }
                if (CanPlaySpell(*this, lock)) {
                    switch (hand[0].id) {
                    case 203: StartSpell(603, lock); return;
                    case 205: StartSpell(605, lock); return;
                    case 207: StartSpell(607, lock); return;
                    case 208: StartSpell(658, lock); return;
                    case 211: StartSpell(611, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k236C) && TryVariants(*this, lock, 3, 563)) return;
                if ((skill_commands & k236B) && TryVariants(*this, lock, 3, 562)) return;
                if (skill_commands & k214C) {
                    if (skill_levels[8] >= 1 && TrySkill(*this, lock, 0, 513)) return;
                    if (skill_levels[4] >= 1 && TrySkill(*this, lock, 0, 506)) return;
                    if (TrySkill(*this, lock, 0, 500)) return;
                }
                if (skill_commands & k214B) {
                    if (skill_levels[8] >= 1 && TrySkill(*this, lock, 0, 512)) return;
                    if (skill_levels[4] >= 1 && TrySkill(*this, lock, 0, 505)) return;
                    if (TrySkill(*this, lock, 0, 500)) return;
                }
                if (skill_commands & k2N2C) {
                    if (skill_levels[10] >= 2 && TrySkill(*this, lock, 2, 553)) return;
                    if (skill_levels[6] >= 2 && TrySkill(*this, lock, 2, 548)) return;
                    if (DefaultSkill(*this, 2) && TrySkill(*this, lock, 2, 543)) return;
                }
                if (skill_commands & k2N2B) {
                    if (skill_levels[10] >= 2 && TrySkill(*this, lock, 2, 552)) return;
                    if (skill_levels[6] >= 2 && TrySkill(*this, lock, 2, 547)) return;
                    if (DefaultSkill(*this, 2) && TrySkill(*this, lock, 2, 542)) return;
                }
            }
        }
    }
    if (TryStrikes(*this, lock, 90, 322, kRepeatBack | kAirDownForward)) return;
    if (TryMarisaB(*this, lock)) return;
    ResolveMarisaC(*this, lock);
}
