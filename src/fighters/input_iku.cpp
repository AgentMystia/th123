#include "fighters/iku.h"
#include "fighters/input_actions.h"

using namespace fighter_input;

namespace {

// The interrupt spends one card without checking the type at the front.
// It can interrupt one more guard action in the air than on the ground.
__forceinline bool TryGuardCard(Iku& p, short lock, bool air) {
    if (p.unknown_89c[1] > 0 &&
        ((p.input.buttons[5] > 0 && p.input.buttons[5] < 3) || p.buffered.buttons[5] > 0) &&
        p.cards > 0 && lock <= p.ActionLock(696) && p.action >= Character::kFirstGuard &&
        p.action <= (air ? Character::kAirGuardAction : Character::kLastGroundGuard)) {
        p.rotation.z = 0;
        p.UseCard(0, 1, 0);
        p.ResetInputHistory();
        p.SetAction(608, air ? 4 : 3);
        return true;
    }
    return false;
}

} // namespace

void Iku::HandleInput() {
    const short lock = pattern->move_lock;
    if (!BeginInput(*this, lock)) return;

    if (!timer_524) {
        if (IsGrounded()) {
            if (TryGuardCard(*this, lock, false)) return;
            if (CardPressed(*this)) {
                if (TrySystemCard(lock)) return;
                if (TryGroundSkillCard(*this, lock)) return;
                if (CanPlaySpell(*this, lock)) {
                    switch (hand[0].id) {
                    case 200: StartSpell(600, lock); return;
                    case 201: StartSpell(601, lock); return;
                    case 202: StartSpell(602, lock); return;
                    case 203: StartSpell(603, lock); return;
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
                if (skill_commands & k623C) {
                    if (skill_levels[9] >= 1 && TrySkill(*this, lock, 1, 531)) return;
                    if (skill_levels[5] >= 1 && TrySkill(*this, lock, 1, 526)) return;
                    if (lock <= ActionLock(521) ||
                        (action >= 500 && action <= kLastSkill && !skill_used[1])) {
                        RecordSkill(*this, 1);
                        // Both sides of the level check start 521 in the game.
                        if (skill_levels[1] >= 2) {
                            StartSkill(521, lock);
                            return;
                        }
                        StartSkill(521, lock);
                        return;
                    }
                }
                if ((skill_commands & k623B) && TryVariants(*this, lock, 1, 520)) return;
                if ((skill_commands & k236C) && TryVariants(*this, lock, 0, 501)) return;
                if ((skill_commands & k236B) && TryVariants(*this, lock, 0, 500)) return;
                if ((skill_commands & k214C) && TryVariants(*this, lock, 3, 561)) return;
                if ((skill_commands & k214B) && TryVariants(*this, lock, 3, 560)) return;
                if (skill_commands & k2N2C) {
                    if (skill_levels[10] >= 1 && TrySkill(*this, lock, 2, 551)) return;
                    if (skill_levels[6] >= 1 && TrySkill(*this, lock, 2, 546, 545)) return;
                    // 2N2C tests the C move's lock but starts the B action.
                    if (TrySkill(*this, lock, 2, 540, 541)) return;
                }
                if ((skill_commands & k2N2B) && TryVariants(*this, lock, 2, 540)) return;
            }
        } else {
            if (TryGuardCard(*this, lock, true)) return;
            if (CardPressed(*this)) {
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 103: PlaySkill(*this, lock, 3, 562); return;
                    case 105: PlaySkill(*this, lock, 1, 527); return;
                    case 107: PlaySkill(*this, lock, 3, 567); return;
                    case 111: PlaySkill(*this, lock, 3, 572); return;
                    }
                }
                if (CanPlaySpell(*this, lock)) {
                    switch (hand[0].id) {
                    case 200: StartSpell(650, lock); return;
                    case 210: StartSpell(660, lock); return;
                    case 211: StartSpell(661, lock); return;
                    // An unsupported spell still takes priority over a motion.
                    default: return;
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k623C) && skill_levels[5] >= 1 &&
                    TrySkill(*this, lock, 1, 528)) return;
                if ((skill_commands & k623B) && skill_levels[5] >= 1 &&
                    TrySkill(*this, lock, 1, 527)) return;
                if (skill_commands & k214C) {
                    if (skill_levels[11] >= 1 && TrySkill(*this, lock, 3, 573)) return;
                    if (skill_levels[7] >= 1 && TrySkill(*this, lock, 3, 568, 573)) return;
                    if (DefaultSkill(*this, 3) && TrySkill(*this, lock, 3, 563)) return;
                }
                if (skill_commands & k214B) {
                    if (skill_levels[11] >= 1 && TrySkill(*this, lock, 3, 572)) return;
                    if (skill_levels[7] >= 1 && TrySkill(*this, lock, 3, 567, 573)) return;
                    if (DefaultSkill(*this, 3) && TrySkill(*this, lock, 3, 562)) return;
                }
            }
        }
    }
    if (TryStrikes(*this, lock, 120.0, 323, kAirDownForward | kSkipFirstCombo)) return;
    ResolveShots(*this, lock, kForwardB | kDownBackC);
}
