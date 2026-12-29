#include "fighters/komachi.h"
#include "fighters/input_actions.h"

using namespace fighter_input;

void Komachi::HandleInput() {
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
                    case 211: StartSpell(611, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k623C) && TryVariants(*this, lock, 1, 521)) return;
                if ((skill_commands & k623B) && TryVariants(*this, lock, 1, 520)) return;
                if ((skill_commands & k236C) && TryVariants(*this, lock, 0, 501)) return;
                if ((skill_commands & k236B) && TryVariants(*this, lock, 0, 500)) return;
                if ((skill_commands & k214C) && TryVariants(*this, lock, 3, 561)) return;
                if ((skill_commands & k214B) && TryVariants(*this, lock, 3, 560)) return;
                if ((skill_commands & k2N2C) && TryVariants(*this, lock, 2, 541)) return;
                if (skill_commands & k2N2B) {
                    if (skill_levels[10] >= 1 && TrySkill(*this, lock, 2, 550)) return;
                    if (skill_levels[6] >= 1 && TrySkill(*this, lock, 2, 545)) return;
                    // VC8 reloads the move lock on each branch of the final
                    // ground command only when the base case stays local.
                    if (lock <= ActionLock(540) ||
                        (action >= 500 && action <= kLastSkill && !skill_used[2])) {
                        RecordSkill(*this, 2);
                        StartSkill(540, lock);
                        return;
                    }
                }
            }
        } else {
            if (CardPressed(*this) && CanPlaySkill(*this, lock)) {
                switch (hand[0].id) {
                case 102: PlaySkill(*this, lock, 2, 542); return;
                case 104: PlaySkill(*this, lock, 0, 507); return;
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k236C) && skill_levels[4] >= 1 &&
                    TrySkill(*this, lock, 0, 508)) return;
                if ((skill_commands & k236B) && skill_levels[4] >= 1 &&
                    TrySkill(*this, lock, 0, 507)) return;
                if ((skill_commands & k2N2C) && DefaultSkill(*this, 2) &&
                    TrySkill(*this, lock, 2, 543)) return;
                if ((skill_commands & k2N2B) && DefaultSkill(*this, 2) &&
                    TrySkill(*this, lock, 2, 542)) return;
            }
        }
    }
    if (TryStrikes(*this, lock, 140, 322, kRepeatCrouch | kAirDownForward)) return;
    ResolveShots(*this, lock, kForwardB | kAirForwardB);
}
