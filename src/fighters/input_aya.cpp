#include "fighters/aya.h"
#include "fighters/input_actions.h"

using namespace fighter_input;

namespace {

__forceinline void ResolveAyaC(Aya& p, short lock) {
    if (!AttackPressed(p, 2)) return;
    if (p.IsGrounded()) {
        if (p.action == Character::kDashForward && !p.input.vertical && Forward(p) &&
            lock <= p.ActionLock(418)) {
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
        if (CanShoot(p, lock, 410) && CanCancelAction(p)) Attack(p, 410);
    } else if (CanCancelAction(p)) {
        if (Down(p) && Forward(p) && CanShoot(p, lock, 416)) {
            Attack(p, 416);
            return;
        }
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

void Aya::HandleInput() {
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
                    case 103: PlaySkill(*this, lock, 3, 560); return;
                    case 104: PlaySkill(*this, lock, 0, 505); return;
                    case 105: PlaySkill(*this, lock, 1, 525); return;
                    case 107: PlaySkill(*this, lock, 3, 565); return;
                    case 108: PlaySkill(*this, lock, 0, 510); return;
                    case 109: PlaySkill(*this, lock, 1, 530); return;
                    case 110: PlaySkill(*this, lock, 2, 550); return;
                    case 111: PlaySkill(*this, lock, 3, 570); return;
                    }
                }
                if (CanPlaySpell(*this, lock)) {
                    switch (hand[0].id) {
                    case 200: StartSpell(600, lock); return;
                    case 201: StartSpell(601, lock); return;
                    case 202: StartSpell(602, lock); return;
                    case 205: StartSpell(605, lock); return;
                    case 206: StartSpell(606, lock); return;
                    case 207: StartSpell(607, lock); return;
                    case 208: StartSpell(608, lock); return;
                    case 211: StartSpell(611, lock); return;
                    case 212: StartSpell(612, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if (skill_commands & k421C) {
                    if (skill_levels[11] >= 1 && TrySkill(*this, lock, 3, 571)) return;
                    if (skill_levels[7] >= 1 && TrySkill(*this, lock, 3, 565)) return;
                    if (TrySkill(*this, lock, 3, 561)) return;
                }
                if ((skill_commands & k421B) && TryVariants(*this, lock, 3, 560)) return;
                if (skill_commands & k236C) {
                    if (skill_levels[8] >= 1 && TrySkill(*this, lock, 0, 511)) return;
                    if (skill_levels[4] >= 1 && TrySkill(*this, lock, 0, 506)) return;
                    if (TrySkill(*this, lock, 0, 500)) return;
                }
                if ((skill_commands & k236B) && TryVariants(*this, lock, 0, 500)) return;
                if ((skill_commands & k214C) && TryVariants(*this, lock, 1, 521)) return;
                if ((skill_commands & k214B) && TryVariants(*this, lock, 1, 520)) return;
                if ((skill_commands & k2N2C) && skill_levels[10] >= 1 &&
                    TrySkill(*this, lock, 2, 551)) return;
                if ((skill_commands & k2N2B) && skill_levels[10] >= 1 &&
                    TrySkill(*this, lock, 2, 550)) return;
            }
        } else {
            if (CardPressed(*this)) {
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 100: PlaySkill(*this, lock, 0, 502); return;
                    case 101: PlaySkill(*this, lock, 1, 522); return;
                    case 102:
                        if (position.y <= 480.0) {
                            PlaySkill(*this, lock, 2, 540);
                            return;
                        }
                        break;
                    case 103: PlaySkill(*this, lock, 3, 562); return;
                    case 104: PlaySkill(*this, lock, 0, 507); return;
                    case 105:
                        if (!skill_105_locked) {
                            PlaySkill(*this, lock, 1, 527);
                            return;
                        }
                        break;
                    case 106: PlaySkill(*this, lock, 2, 545); return;
                    case 107: PlaySkill(*this, lock, 3, 567); return;
                    case 109: PlaySkill(*this, lock, 1, 532); return;
                    case 110: PlaySkill(*this, lock, 2, 552); return;
                    case 111: PlaySkill(*this, lock, 3, 573); return;
                    }
                }
                if (CanPlaySpell(*this, lock)) {
                    switch (hand[0].id) {
                    case 203: StartSpell(603, lock); return;
                    case 207: StartSpell(657, lock); return;
                    case 208: StartSpell(658, lock); return;
                    case 211: StartSpell(661, lock); return;
                    case 212: StartSpell(662, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if (skill_commands & k421C) {
                    if (skill_levels[11] >= 1 && TrySkill(*this, lock, 3, 573)) return;
                    if (skill_levels[7] >= 1 && TrySkill(*this, lock, 3, 567)) return;
                    if (skill_levels[3] >= 1 && !skill_levels[11] && TrySkill(*this, lock, 3, 563)) return;
                }
                if (skill_commands & k421B) {
                    if (skill_levels[11] >= 1 && TrySkill(*this, lock, 3, 573)) return;
                    // Air 421B checks the third column for a chain cancel
                    // but records this skill in the fourth column.
                    if (skill_levels[7] >= 1 &&
                        (lock <= ActionLock(567) ||
                         (action >= 500 && action <= kLastSkill && !skill_used[2]))) {
                        RecordSkill(*this, 3);
                        StartSkill(567, lock);
                        return;
                    }
                    if (skill_levels[3] >= 1 && TrySkill(*this, lock, 3, 562)) return;
                }
                if (skill_commands & k236C) {
                    if (skill_levels[4] >= 1 && TrySkill(*this, lock, 0, 508)) return;
                    if (DefaultSkill(*this, 0) && TrySkill(*this, lock, 0, 502)) return;
                }
                if (skill_commands & k236B) {
                    if (skill_levels[4] >= 1 && TrySkill(*this, lock, 0, 507)) return;
                    if (DefaultSkill(*this, 0) && TrySkill(*this, lock, 0, 502)) return;
                }
                if (skill_commands & k214C) {
                    if (skill_levels[9] >= 1 && TrySkill(*this, lock, 1, 533)) return;
                    if (!skill_105_locked && skill_levels[5] >= 1 &&
                        TrySkill(*this, lock, 1, 528)) return;
                    if (DefaultSkill(*this, 1) && TrySkill(*this, lock, 1, 523)) return;
                }
                if (skill_commands & k214B) {
                    if (skill_levels[9] >= 1 && TrySkill(*this, lock, 1, 532)) return;
                    if (!skill_105_locked && skill_levels[5] >= 1 &&
                        TrySkill(*this, lock, 1, 527)) return;
                    if (DefaultSkill(*this, 1) && TrySkill(*this, lock, 1, 522)) return;
                }
                if (skill_commands & k2N2C) {
                    if (skill_levels[10] >= 1 && TrySkill(*this, lock, 2, 553)) return;
                    if (skill_levels[6] >= 1 && TrySkill(*this, lock, 2, 546)) return;
                    if (position.y <= 480.0 && TrySkill(*this, lock, 2, 540)) return;
                }
                if (skill_commands & k2N2B) {
                    if (skill_levels[10] >= 1 && TrySkill(*this, lock, 2, 552)) return;
                    if (skill_levels[6] >= 1 && TrySkill(*this, lock, 2, 545)) return;
                    if (position.y <= 480.0 && TrySkill(*this, lock, 2, 540)) return;
                }
            }
        }
    }
    if (TryStrikes(*this, lock, 90, 322, kRepeatBack | kRepeatCrouch)) return;
    if (TryBShot(*this, lock, kForwardB)) return;
    ResolveAyaC(*this, lock);
}
