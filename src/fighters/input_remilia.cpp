#include "fighters/remilia.h"
#include "fighters/input_actions.h"

using namespace fighter_input;

namespace {

__forceinline void ResolveRemiliaC(Remilia& p, short lock) {
    if (!AttackPressed(p, 2)) return;
    if (p.IsGrounded()) {
        if (!CanCancelAction(p)) return;
        if (Down(p) && Forward(p) && CanShoot(p, lock, 412)) {
            Attack(p, 412);
            return;
        }
        if (Down(p) && CanShoot(p, lock, 412)) {
            Attack(p, 412);
            return;
        }
        if (CanShoot(p, lock, 410) && CanCancelAction(p)) Attack(p, 410);
    } else {
        if (CanCancelAction(p)) {
            if (p.input.vertical <= 0 && Forward(p) && CanShoot(p, lock, 414)) {
                Attack(p, 414);
                return;
            }
            if (p.input.vertical > 0 && CanShoot(p, lock, 416)) {
                Attack(p, 416);
                return;
            }
        }
        if (CanShoot(p, lock, 414) && CanCancelAction(p)) Attack(p, 414);
    }
}

} // namespace

void Remilia::HandleInput() {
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
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k623C) && TryVariants(*this, lock, 2, 541)) return;
                if ((skill_commands & k623B) && TryVariants(*this, lock, 2, 540)) return;
                if ((skill_commands & k236C) && TryVariants(*this, lock, 0, 501)) return;
                if ((skill_commands & k236B) && TryVariants(*this, lock, 0, 500)) return;
                if (skill_commands & k214C) {
                    if (skill_levels[9] >= 1 && TrySkill(*this, lock, 1, 531)) return;
                    if (skill_levels[5] >= 1 && TrySkill(*this, lock, 1, 526, 525)) return;
                    if (TrySkill(*this, lock, 1, 521, 520)) return;
                }
                if ((skill_commands & k214B) && TryVariants(*this, lock, 1, 520)) return;
                if ((skill_commands & k2N2C) && TryVariants(*this, lock, 3, 561)) return;
                if (skill_commands & k2N2B) {
                    if (skill_levels[11] >= 1 && TrySkill(*this, lock, 3, 570)) return;
                    if (skill_levels[7] >= 1 && TrySkill(*this, lock, 3, 565)) return;
                    if (lock <= ActionLock(560) ||
                        (action >= 500 && action <= kLastSkill && !skill_used[3])) {
                        RecordSkill(*this, 3);
                        StartSkill(560, lock);
                        return;
                    }
                }
            }
        } else {
            if (CardPressed(*this)) {
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 103: PlaySkill(*this, lock, 3, 560); return;
                    case 105: PlaySkill(*this, lock, 1, 527); return;
                    case 107: PlaySkill(*this, lock, 3, 565); return;
                    }
                }
                if (CanPlaySpell(*this, lock) && hand[0].id == 206) {
                    StartSpell(606, lock);
                    return;
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k214C) && skill_levels[5] >= 1 &&
                    TrySkill(*this, lock, 1, 528)) return;
                if ((skill_commands & k214B) && skill_levels[5] >= 1 &&
                    TrySkill(*this, lock, 1, 527)) return;
                if (skill_commands & k2N2C) {
                    if (skill_levels[7] >= 1 && TrySkill(*this, lock, 3, 566)) return;
                    if (DefaultSkill(*this, 3) && TrySkill(*this, lock, 3, 561)) return;
                }
                if (skill_commands & k2N2B) {
                    if (skill_levels[7] >= 1 && TrySkill(*this, lock, 3, 565, 566)) return;
                    if (DefaultSkill(*this, 3) && TrySkill(*this, lock, 3, 560)) return;
                }
            }
        }
    }
    if (TryStrikes(*this, lock, 90, 322, kRepeatBack | kRemiliaChain | kFacingRelativeUp)) return;
    if (TryBShot(*this, lock, kForwardB | kNoDashShots)) return;
    ResolveRemiliaC(*this, lock);
}
