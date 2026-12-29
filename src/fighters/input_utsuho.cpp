#include "fighters/utsuho.h"
#include "fighters/input_actions.h"

using namespace fighter_input;

void Utsuho::HandleInput() {
    const short lock = pattern->move_lock;
    if (!BeginInput(*this, lock)) return;

    if (!timer_524) {
        if (IsGrounded()) {
            if (CardPressed(*this)) {
                if (TrySystemCard(lock)) return;
                if (TryGroundSkillCard(*this, lock)) return;
                if (TryAllGroundSpells(*this, lock)) return;
            }
            if (CanUseSkill()) {
                if (skill_commands & k623C) {
                    if (skill_levels[8] >= 1 && TrySkill(*this, lock, 0, 510)) return;
                    if (skill_levels[4] >= 1 && TrySkill(*this, lock, 0, 506)) return;
                    if (TrySkill(*this, lock, 0, 501)) return;
                }
                if ((skill_commands & k623B) && TryVariants(*this, lock, 0, 500)) return;
                if ((skill_commands & k236C) && TryVariants(*this, lock, 1, 521)) return;
                if ((skill_commands & k236B) && TryVariants(*this, lock, 1, 520)) return;
                if ((skill_commands & k214C) && TryVariants(*this, lock, 3, 561)) return;
                if ((skill_commands & k214B) && TryVariants(*this, lock, 3, 560)) return;
                if ((skill_commands & k2N2C) && TryVariants(*this, lock, 2, 541)) return;
                if ((skill_commands & k2N2B) && TryVariants(*this, lock, 2, 540)) return;
            }
        } else {
            if (CardPressed(*this)) {
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 101: PlaySkill(*this, lock, 1, 522); return;
                    case 102: PlaySkill(*this, lock, 2, 542); return;
                    case 103: PlaySkill(*this, lock, 3, 562); return;
                    case 104: PlaySkill(*this, lock, 0, 505); return;
                    case 107: PlaySkill(*this, lock, 3, 567); return;
                    case 110: PlaySkill(*this, lock, 2, 552); return;
                    case 111: PlaySkill(*this, lock, 3, 572); return;
                    }
                }
                if (CanPlaySpell(*this, lock)) {
                    switch (hand[0].id) {
                    case 200: StartSpell(650, lock); return;
                    case 203: StartSpell(653, lock); return;
                    case 205: StartSpell(655, lock); return;
                    case 209: StartSpell(659, lock); return;
                    case 210: StartSpell(610, lock); return;
                    case 212: StartSpell(662, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k623C) && skill_levels[4] >= 1 &&
                    TrySkill(*this, lock, 0, 506)) return;
                if ((skill_commands & k623B) && skill_levels[4] >= 1 &&
                    TrySkill(*this, lock, 0, 505)) return;
                if ((skill_commands & k236C) && DefaultSkill(*this, 1) &&
                    TrySkill(*this, lock, 1, 523)) return;
                if ((skill_commands & k236B) && DefaultSkill(*this, 1) &&
                    TrySkill(*this, lock, 1, 522)) return;
                if (skill_commands & k214C) {
                    if (skill_levels[11] >= 1 && TrySkill(*this, lock, 3, 573)) return;
                    if (skill_levels[7] >= 1 && TrySkill(*this, lock, 3, 568)) return;
                    if (DefaultSkill(*this, 3) && TrySkill(*this, lock, 3, 563)) return;
                }
                if (skill_commands & k214B) {
                    if (skill_levels[11] >= 1 && TrySkill(*this, lock, 3, 572)) return;
                    if (skill_levels[7] >= 1 && TrySkill(*this, lock, 3, 567)) return;
                    if (DefaultSkill(*this, 3) && TrySkill(*this, lock, 3, 562)) return;
                }
                if (skill_commands & k2N2C) {
                    if (skill_levels[10] >= 1 && TrySkill(*this, lock, 2, 553)) return;
                    if (DefaultSkill(*this, 2) && TrySkill(*this, lock, 2, 543)) return;
                }
                if (skill_commands & k2N2B) {
                    if (skill_levels[10] >= 1 && TrySkill(*this, lock, 2, 552)) return;
                    if (DefaultSkill(*this, 2) && TrySkill(*this, lock, 2, 542)) return;
                }
            }
        }
    }
    if (TryStrikes(*this, lock, 180, 322, kAirDownForward)) return;
    ResolveShots(*this, lock, kForwardB | kAirForwardB);
}
