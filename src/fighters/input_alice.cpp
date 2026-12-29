#include "fighters/alice.h"
#include "fighters/input_actions.h"

using namespace fighter_input;

namespace {

// Check the action lock before reading the doll count. The B and C
// versions have distinct thresholds and air actions.
__forceinline bool TryDolls(Alice& p, short lock, short id, short lock_id, int threshold,
                            bool require_stock) {
    if (p.skill_levels[7] >= 1 &&
        (lock <= p.ActionLock(lock_id) ||
         (p.action >= 500 && p.action <= Character::kLastSkill && !p.skill_used[3])) &&
        (require_stock ? p.doll_counts[Alice::kStored] >= threshold :
         threshold == 3 ? p.doll_counts[Alice::kStored] <= 2 : p.doll_counts[Alice::kStored] == 0)) {
        RecordSkill(p, 3);
        p.StartSkill(id, lock);
        return true;
    }
    return false;
}

__forceinline bool GroundDoubleDown(Alice& p, short lock, short id, int threshold) {
    if (p.doll_counts[Alice::kPlaced] >= 1 && p.skill_levels[11] >= 1 && TrySkill(p, lock, 3, 570)) return true;
    if (TryDolls(p, lock, id, id, threshold, true)) return true;
    if (TryDolls(p, lock, 568, 568, threshold, false)) return true;
    return p.doll_counts[Alice::kPlaced] >= 1 && TrySkill(p, lock, 3, 560);
}

__forceinline bool TryAliceB(Alice& p, short lock) {
    if (!AttackPressed(p, 1)) return false;
    if (p.IsGrounded() == true) return TryGroundB(p, lock, kForwardB);
    if (!CanCancelAction(p)) return false;
    if (Down(p) && CanShoot(p, lock, 406)) {
        Attack(p, 406);
        return true;
    }
    if (Forward(p) && CanShoot(p, lock, 405)) {
        Attack(p, 405);
        return true;
    }
    if (CanShoot(p, lock, 404) && CanCancelAction(p)) {
        Attack(p, 404);
        return true;
    }
    return false;
}

__forceinline void ResolveAliceC(Alice& p, short lock) {
    if (!AttackPressed(p, 2)) return;
    if (p.IsGrounded()) {
        if (p.action == Character::kDashForward && !p.input.vertical && Forward(p)) {
            Attack(p, 418);
            return;
        }
        if (!CanCancelAction(p)) return;
        if (Down(p) && Forward(p) && CanShoot(p, lock, 412)) {
            Attack(p, 412);
            return;
        }
        if (Down(p) && CanShoot(p, lock, 412)) {
            Attack(p, 412);
            return;
        }
        if (!p.input.vertical && Forward(p) && CanShoot(p, lock, 411)) {
            Attack(p, 411);
            return;
        }
        if (!p.input.vertical && Back(p) && CanShoot(p, lock, 419)) {
            Attack(p, 419);
            return;
        }
        if (CanShoot(p, lock, 410) && CanCancelAction(p)) Attack(p, 410);
    } else if (CanCancelAction(p)) {
        if (Down(p) && CanShoot(p, lock, 416)) {
            Attack(p, 416);
            return;
        }
        if (!p.input.vertical && Forward(p) && CanShoot(p, lock, 415)) {
            Attack(p, 415);
            return;
        }
        if (CanShoot(p, lock, 414) && CanCancelAction(p)) Attack(p, 414);
    }
}

} // namespace

void Alice::HandleInput() {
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
                    case 103:
                        if (doll_counts[Alice::kPlaced] >= 1) {
                            PlaySkill(*this, lock, 3, 560);
                            return;
                        }
                        break;
                    case 104: PlaySkill(*this, lock, 0, 505); return;
                    case 105: PlaySkill(*this, lock, 1, 525); return;
                    case 106: PlaySkill(*this, lock, 2, 545); return;
                    case 107:
                        RecordSkill(*this, 3);
                        UseFourColumnSkill();
                        if (doll_counts[Alice::kStored] >= 3) {
                            StartSkill(566, lock);
                        } else {
                            StartSkill(568, lock);
                        }
                        return;
                    case 108: PlaySkill(*this, lock, 0, 510); return;
                    case 109: PlaySkill(*this, lock, 1, 530); return;
                    case 110: PlaySkill(*this, lock, 2, 550); return;
                    case 111:
                        if (doll_counts[Alice::kPlaced] >= 1) {
                            PlaySkill(*this, lock, 3, 570);
                            return;
                        }
                        break;
                    }
                }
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
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k623C) && TryVariants(*this, lock, 1, 521)) return;
                if ((skill_commands & k623B) && TryVariants(*this, lock, 1, 520)) return;
                if ((skill_commands & k236C) && TryVariants(*this, lock, 0, 501)) return;
                if ((skill_commands & k236B) && TryVariants(*this, lock, 0, 500)) return;
                if ((skill_commands & k214C) && TryVariants(*this, lock, 2, 541)) return;
                if ((skill_commands & k214B) && TryVariants(*this, lock, 2, 540)) return;
                if ((skill_commands & k2N2B) && GroundDoubleDown(*this, lock, 566, 3)) return;
                if ((skill_commands & k2N2C) && GroundDoubleDown(*this, lock, 565, 1)) return;
            }
        } else {
            if (CardPressed(*this)) {
                if (CanPlaySpell(*this, lock)) {
                    switch (hand[0].id) {
                    case 202: StartSpell(652, lock); return;
                    case 207: StartSpell(657, lock); return;
                    case 209: StartSpell(659, lock); return;
                    case 210: StartSpell(660, lock); return;
                    }
                }
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 101: PlaySkill(*this, lock, 1, 522); return;
                    case 102: PlaySkill(*this, lock, 2, 542); return;
                    case 104: PlaySkill(*this, lock, 0, 507); return;
                    case 106: PlaySkill(*this, lock, 2, 547); return;
                    case 107:
                        if (doll_counts[Alice::kStored] >= 3) {
                            PlaySkill(*this, lock, 3, 569);
                            return;
                        }
                        break;
                    case 108: PlaySkill(*this, lock, 0, 512); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k623C) && DefaultSkill(*this, 1) &&
                    TrySkill(*this, lock, 1, 523)) return;
                if ((skill_commands & k623B) && DefaultSkill(*this, 1) &&
                    TrySkill(*this, lock, 1, 522)) return;
                if (skill_commands & k214C) {
                    if (skill_levels[6] >= 1 && TrySkill(*this, lock, 2, 548)) return;
                    if (DefaultSkill(*this, 2) && TrySkill(*this, lock, 2, 543, 546)) return;
                }
                if (skill_commands & k214B) {
                    if (skill_levels[6] >= 1 && TrySkill(*this, lock, 2, 547)) return;
                    if (DefaultSkill(*this, 2) && TrySkill(*this, lock, 2, 542, 545)) return;
                }
                if (skill_commands & k236C) {
                    if (skill_levels[8] >= 1 && TrySkill(*this, lock, 0, 513)) return;
                    if (skill_levels[4] >= 1 && TrySkill(*this, lock, 0, 508)) return;
                }
                if (skill_commands & k236B) {
                    if (skill_levels[8] >= 1 && TrySkill(*this, lock, 0, 512)) return;
                    if (skill_levels[4] >= 1 && TrySkill(*this, lock, 0, 507)) return;
                }
                if ((skill_commands & k2N2B) && TryDolls(*this, lock, 569, 566, 3, true)) return;
                if ((skill_commands & k2N2C) && TryDolls(*this, lock, 567, 565, 1, true)) return;
            }
        }
    }
    if (TryStrikes(*this, lock, 140, 322, kRepeatBack)) return;
    if (TryAliceB(*this, lock)) return;
    ResolveAliceC(*this, lock);
}
