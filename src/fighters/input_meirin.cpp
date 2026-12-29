#include "fighters/meirin.h"
#include "fighters/input_actions.h"

using namespace fighter_input;

void Meirin::HandleInput() {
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
                    case 211: StartSpell(611, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k623C) && TryVariants(*this, lock, 1, 521)) return;
                if ((skill_commands & k623B) && TryVariants(*this, lock, 1, 520)) return;
                if ((skill_commands & k236C) && TryVariants(*this, lock, 3, 561)) return;
                if ((skill_commands & k236B) && TryVariants(*this, lock, 3, 560)) return;
                if ((skill_commands & k214C) && TryVariants(*this, lock, 0, 501)) return;
                if ((skill_commands & k214B) && TryVariants(*this, lock, 0, 500)) return;
                if ((skill_commands & k2N2C) && TryVariants(*this, lock, 2, 541)) return;
                if ((skill_commands & k2N2B) && TryVariants(*this, lock, 2, 540)) return;
            }
        } else {
            if (CardPressed(*this)) {
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 108:
                        if (skill_levels[8] >= 1) {
                            PlaySkill(*this, lock, 0, 512);
                            return;
                        }
                        break;
                    case 111: PlaySkill(*this, lock, 3, 572); return;
                    }
                }
                // The spell check still reads the hand, but no air spells are assigned.
                CanPlaySpell(*this, lock);
            }
            if (CanUseSkill()) {
                if ((skill_commands & k236C) && skill_levels[11] >= 1 &&
                    TrySkill(*this, lock, 3, 573)) return;
                if ((skill_commands & k236B) && skill_levels[11] >= 1 &&
                    TrySkill(*this, lock, 3, 572)) return;
                if ((skill_commands & k214C) && skill_levels[8] >= 2 &&
                    TrySkill(*this, lock, 0, 513, 512)) return;
                if ((skill_commands & k214B) && skill_levels[8] >= 2 &&
                    TrySkill(*this, lock, 0, 512)) return;
            }
        }
    }
    if (TryStrikes(*this, lock, 110.0, 322,
                   kRepeatBack | kRepeatCrouch | kAirDownForward | kDirectionalCombo)) return;
    ResolveShots(*this, lock, kForwardB | kAirForwardB | kNoAirDownC | kAllowUpForwardB);
}
