#include "fighters/sanae.h"
#include "fighters/input_actions.h"

using namespace fighter_input;

namespace {

// Forward and back call different assistants. Both can fall through to
// the neutral shot while their individual cooldowns are running.
__forceinline void ResolveSanaeC(Sanae& p, short lock) {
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
        if (!p.input.vertical && Forward(p) && p.assist_cooldowns[0] <= 0 &&
            CanShoot(p, lock, 411)) {
            Attack(p, 411);
            return;
        }
        if (!p.input.vertical && Back(p) && p.assist_cooldowns[1] <= 0 &&
            CanShoot(p, lock, 413)) {
            Attack(p, 413);
            return;
        }
        if (CanShoot(p, lock, 410) && CanCancelAction(p)) Attack(p, 410);
    } else {
        if (CanCancelAction(p)) {
            if (p.assist_cooldowns[0] <= 0 && p.input.vertical <= 0 && Forward(p) &&
                CanShoot(p, lock, 415)) {
                Attack(p, 415);
                return;
            }
            if (!p.input.vertical && Back(p) && p.assist_cooldowns[1] <= 0 &&
                CanShoot(p, lock, 417)) {
                Attack(p, 417);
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

void Sanae::HandleInput() {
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
                    case 102:
                        if (assist_cooldowns[0] <= 0) {
                            PlaySkill(*this, lock, 2, 540);
                            return;
                        }
                        break;
                    case 103:
                        if (assist_cooldowns[1] <= 0) {
                            PlaySkill(*this, lock, 3, 560);
                            return;
                        }
                        break;
                    case 104: PlaySkill(*this, lock, 0, 505); return;
                    case 105: PlaySkill(*this, lock, 1, 525); return;
                    case 106:
                        if (assist_cooldowns[0] <= 0) {
                            PlaySkill(*this, lock, 2, 545);
                            return;
                        }
                        break;
                    case 107:
                        if (assist_cooldowns[1] <= 0) {
                            PlaySkill(*this, lock, 3, 565);
                            return;
                        }
                        break;
                    case 108: PlaySkill(*this, lock, 0, 510); return;
                    case 109: PlaySkill(*this, lock, 1, 530); return;
                    case 110:
                        if (assist_cooldowns[0] <= 0) {
                            PlaySkill(*this, lock, 2, 550);
                            return;
                        }
                        break;
                    case 111:
                        if (assist_cooldowns[1] <= 0) {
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
                    case 212: StartSpell(612, lock); return;
                    case 213: StartSpell(613, lock); return;
                    case 214: StartSpell(614, lock); return;
                    case 215: StartSpell(615, lock); return;
                    case 216: StartSpell(616, lock); return;
                    case 217: StartSpell(617, lock); return;
                    case 218: StartSpell(618, lock); return;
                    case 219: StartSpell(619, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if (!assist_cooldowns[0]) {
                    if ((skill_commands & k623C) && TryVariants(*this, lock, 2, 541)) return;
                    if ((skill_commands & k623B) && TryVariants(*this, lock, 2, 540)) return;
                }
                if (!assist_cooldowns[1]) {
                    if ((skill_commands & k214C) && TryVariants(*this, lock, 3, 561)) return;
                    if ((skill_commands & k214B) && TryVariants(*this, lock, 3, 560)) return;
                }
                if ((skill_commands & k236C) && TryVariants(*this, lock, 0, 501)) return;
                if ((skill_commands & k236B) && TryVariants(*this, lock, 0, 500)) return;
                if ((skill_commands & k2N2C) && TryVariants(*this, lock, 1, 521)) return;
                if ((skill_commands & k2N2B) && TryVariants(*this, lock, 1, 520)) return;
            }
        } else {
            if (CardPressed(*this)) {
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 102:
                        if (assist_cooldowns[0] <= 0) {
                            PlaySkill(*this, lock, 2, 542);
                            return;
                        }
                        break;
                    case 103:
                        if (assist_cooldowns[1] <= 0) {
                            PlaySkill(*this, lock, 3, 562);
                            return;
                        }
                        break;
                    case 105: PlaySkill(*this, lock, 1, 527); return;
                    case 106:
                        if (assist_cooldowns[0] <= 0) {
                            PlaySkill(*this, lock, 2, 547);
                            return;
                        }
                        break;
                    case 108: PlaySkill(*this, lock, 0, 512); return;
                    case 110:
                        if (assist_cooldowns[0] <= 0) {
                            PlaySkill(*this, lock, 2, 552);
                            return;
                        }
                        break;
                    }
                }
                if (CanPlaySpell(*this, lock) && hand[0].id == 201) {
                    StartSpell(651, lock);
                    return;
                }
            }
            if (CanUseSkill()) {
                if (!assist_cooldowns[0]) {
                    if (skill_commands & k623C) {
                        if (skill_levels[10] >= 1 && TrySkill(*this, lock, 2, 553)) return;
                        if (skill_levels[6] >= 1 && TrySkill(*this, lock, 2, 548)) return;
                        if (DefaultSkill(*this, 2) && TrySkill(*this, lock, 2, 543)) return;
                    }
                    if (skill_commands & k623B) {
                        if (skill_levels[10] >= 1 && TrySkill(*this, lock, 2, 552)) return;
                        if (skill_levels[6] >= 1 && TrySkill(*this, lock, 2, 547)) return;
                        if (DefaultSkill(*this, 2) && TrySkill(*this, lock, 2, 542)) return;
                    }
                }
                if ((skill_commands & k236C) && skill_levels[8] >= 1 &&
                    TrySkill(*this, lock, 0, 513)) return;
                if ((skill_commands & k236B) && skill_levels[8] >= 1 &&
                    TrySkill(*this, lock, 0, 512)) return;
                if (!assist_cooldowns[1]) {
                    if ((skill_commands & k214C) && DefaultSkill(*this, 3) &&
                        TrySkill(*this, lock, 3, 563)) return;
                    if ((skill_commands & k214B) && DefaultSkill(*this, 3) &&
                        TrySkill(*this, lock, 3, 562)) return;
                }
                if ((skill_commands & k2N2C) && skill_levels[5] >= 1 &&
                    TrySkill(*this, lock, 1, 528)) return;
                if ((skill_commands & k2N2B) && skill_levels[5] >= 1 &&
                    TrySkill(*this, lock, 1, 527)) return;
            }
        }
    }
    if (TryStrikes(*this, lock, 120.0, 322, kRepeatBack | kAirDownForward)) return;
    if (TryBShot(*this, lock, kForwardB)) return;
    ResolveSanaeC(*this, lock);
}
