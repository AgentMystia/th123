#include "fighters/suika.h"
#include "fighters/input_actions.h"

using namespace fighter_input;

void Suika::HandleInput() {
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
            if (CanUseSkill()) {
                if ((skill_commands & k623C) && TryVariants(*this, lock, 1, 521)) return;
                if ((skill_commands & k623B) && TryVariants(*this, lock, 1, 520)) return;
                if ((skill_commands & k236C) && TryVariants(*this, lock, 0, 501)) return;
                if ((skill_commands & k236B) && TryVariants(*this, lock, 0, 500)) return;
                if ((skill_commands & k214C) && TryVariants(*this, lock, 2, 541)) return;
                if ((skill_commands & k214B) && TryVariants(*this, lock, 2, 540)) return;
                if ((skill_commands & k2N2C) && TryVariants(*this, lock, 3, 561)) return;
                if ((skill_commands & k2N2B) && TryVariants(*this, lock, 3, 560)) return;
            }
        } else {
            if (CardPressed(*this)) {
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 101: PlaySkill(*this, lock, 1, 522); return;
                    case 102: PlaySkill(*this, lock, 2, 542); return;
                    case 104: PlaySkill(*this, lock, 0, 507); return;
                    case 106:
                        if (!mist_active) {
                            PlaySkill(*this, lock, 2, 547);
                            return;
                        }
                        break;
                    case 108: PlaySkill(*this, lock, 0, 512); return;
                    }
                }
                if (CanPlaySpell(*this, lock) && hand[0].id == 200) {
                    StartSpell(650, lock);
                    return;
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k623C) && DefaultSkill(*this, 1) &&
                    TrySkill(*this, lock, 1, 523)) return;
                if ((skill_commands & k623B) && DefaultSkill(*this, 1) &&
                    TrySkill(*this, lock, 1, 522)) return;
                if (skill_commands & k214C) {
                    if (!mist_active && skill_levels[6] >= 1 &&
                        TrySkill(*this, lock, 2, 548)) return;
                    if (skill_levels[2] >= 1 && TrySkill(*this, lock, 2, 543)) return;
                }
                if (skill_commands & k214B) {
                    if (!mist_active && skill_levels[6] >= 1 &&
                        TrySkill(*this, lock, 2, 547)) return;
                    if (skill_levels[2] >= 1 && TrySkill(*this, lock, 2, 542)) return;
                }
                if (skill_commands & k236C) {
                    if (skill_levels[8] >= 1 && TrySkill(*this, lock, 0, 513)) return;
                    if (skill_levels[4] >= 1 && TrySkill(*this, lock, 0, 508)) return;
                }
                if (skill_commands & k236B) {
                    if (skill_levels[8] >= 1 && TrySkill(*this, lock, 0, 512)) return;
                    if (skill_levels[4] >= 1 && TrySkill(*this, lock, 0, 507)) return;
                }
            }
        }
    }
    if (TryStrikes(*this, lock, 160, 322, kAirDownForward)) return;
    ResolveShots(*this, lock, kForwardB | kAirForwardB | kRecordBackC);
}
