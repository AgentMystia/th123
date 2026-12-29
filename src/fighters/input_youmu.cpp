#include "fighters/youmu.h"
#include "fighters/input_locked_shots.h"

using namespace fighter_input;

namespace {

__forceinline void FollowUp(Youmu& p, short next) {
    if ((p.skill_commands & k214C) && p.skill_levels[2] >= 2) {
        p.ResetInputHistory();
        p.SetAction(540);
        p.SetSequence(6);
    } else {
        p.ResetInputHistory();
        p.SetAction(540);
        p.SetSequence(next);
    }
}

__forceinline bool TryYoumuStrike(Youmu& p, short lock) {
    if (!AttackPressed(p, 0)) return false;
    if (p.IsGrounded()) {
        if (p.action == Character::kDashForward && !p.input.vertical && Forward(p) &&
            lock <= p.ActionLock(305)) {
            Attack(p, 305);
            return true;
        }
        if (CanCancelAction(p)) {
            if ((p.input.vertical > 0 || p.buffered.vertical > 0) && Forward(p) &&
                lock <= p.ActionLock(304)) {
                Attack(p, 304);
                return true;
            }
            if (p.input.vertical > 0 || p.buffered.vertical > 0) {
                if ((p.input.horizontal * p.direction < 0 || p.buffered.horizontal * p.direction < 0) &&
                    (lock <= p.ActionLock(303) || p.action == 303)) {
                    Attack(p, 303);
                    return true;
                }
                if (fabs(p.position.x - p.opponent->position.x) > 80 &&
                    lock <= p.ActionLock(311) && CanCancelAction(p)) {
                    Attack(p, 311);
                    return true;
                }
                if (lock <= p.ActionLock(303) || p.action == 303) {
                    Attack(p, 303);
                    return true;
                }
            }
            if (!p.input.vertical && Forward(p)) {
                if (p.action == 305 && p.sequence == 0 && p.frame <= 5) {
                    p.rotation.z = 0;
                    p.SetAction(305);
                    p.SetSequence(1);
                    p.ResetInputBuffer();
                    return true;
                }
                if (lock <= p.ActionLock(302)) {
                    Attack(p, 302);
                    return true;
                }
            }
        }
        if (TryGroundChain(p, lock, 90, 323, kRepeatBack | kRequireAttack)) return true;
    } else if (TryAirStrike(p, lock, kAirDownForward)) {
        return true;
    }
    return false;
}

} // namespace

void Youmu::HandleInput() {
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
                    case 212: StartSpell(612, lock); return;
                    }
                }
            }
            if (spirit >= 0 && (skill_commands & (k214B | k214C)) &&
                (action == 540 || action == 541)) {
                if (sequence == 1 && frame >= 6) FollowUp(*this, 2);
                if (sequence == 0 && frame >= 7) FollowUp(*this, 1);
            }
            if (CanUseSkill()) {
                if ((skill_commands & k623C) && TryVariants(*this, lock, 1, 521)) return;
                if ((skill_commands & k623B) && TryVariants(*this, lock, 1, 520)) return;
                if (skill_commands & k214C) {
                    if (skill_levels[10] >= 1 && TrySkill(*this, lock, 2, 551, 550)) return;
                    if (skill_levels[6] >= 1 && TrySkill(*this, lock, 2, 546)) return;
                    if (TrySkill(*this, lock, 2, 541)) return;
                }
                if ((skill_commands & k214B) && TryVariants(*this, lock, 2, 540)) return;
                if (skill_commands & k236C) {
                    if (skill_levels[8] >= 1 && TrySkill(*this, lock, 0, 511)) return;
                    if (skill_levels[4] >= 1 && TrySkill(*this, lock, 0, 506)) return;
                    if (TrySkill(*this, lock, 0, 500)) return;
                }
                if ((skill_commands & k236B) && TryVariants(*this, lock, 0, 500)) return;
                if ((skill_commands & k2N2C) && TryVariants(*this, lock, 3, 561)) return;
                if ((skill_commands & k2N2B) && TryVariants(*this, lock, 3, 560)) return;
            }
        } else {
            if (CardPressed(*this)) {
                if (CanPlaySkill(*this, lock) && hand[0].id == 111) {
                    PlaySkill(*this, lock, 3, 572);
                    return;
                }
                if (CanPlaySpell(*this, lock)) {
                    ResetInputHistory();
                    return;
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k2N2C) && skill_levels[11] >= 1 &&
                    TrySkill(*this, lock, 3, 573)) return;
                if ((skill_commands & k2N2B) && skill_levels[11] >= 1 &&
                    TrySkill(*this, lock, 3, 572)) return;
            }
        }
    }
    if (TryYoumuStrike(*this, lock)) return;
    ResolveLockedShots(*this, lock, kForwardB | kForwardC);
}
