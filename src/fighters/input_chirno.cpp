#include "fighters/chirno.h"
#include "fighters/input_actions.h"

using namespace fighter_input;

void Chirno::HandleInput() {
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
                if ((skill_commands & k623C) && TryVariants(*this, lock, 3, 561)) return;
                if ((skill_commands & k623B) && TryVariants(*this, lock, 3, 560)) return;
                if (skill_commands & k236C) {
                    if (skill_levels[8] >= 1 && TrySkill(*this, lock, 0, 510)) return;
                    if (skill_levels[4] >= 1 && TrySkill(*this, lock, 0, 506)) return;
                    if (TrySkill(*this, lock, 0, 501)) return;
                }
                if ((skill_commands & k236B) && TryVariants(*this, lock, 0, 500)) return;
                if ((skill_commands & k214C) && TryVariants(*this, lock, 1, 521)) return;
                if ((skill_commands & k214B) && TryVariants(*this, lock, 1, 520)) return;
                if (skill_commands & k2N2C) {
                    if (skill_levels[10] >= 1 && TrySkill(*this, lock, 2, 550)) return;
                    if (skill_levels[6] >= 1 && TrySkill(*this, lock, 2, 546)) return;
                    if (TrySkill(*this, lock, 2, 541)) return;
                }
                if ((skill_commands & k2N2B) && TryVariants(*this, lock, 2, 540)) return;
            }
        } else {
            if (CardPressed(*this)) {
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 100: PlaySkill(*this, lock, 0, 502); return;
                    case 103: PlaySkill(*this, lock, 3, 562); return;
                    case 105:
                        if (skill_levels[5] >= 1) {
                            PlaySkill(*this, lock, 1, 527);
                            return;
                        }
                        break;
                    case 106: PlaySkill(*this, lock, 2, 547); return;
                    case 108: PlaySkill(*this, lock, 0, 512); return;
                    case 109: PlaySkill(*this, lock, 1, 532); return;
                    case 111: PlaySkill(*this, lock, 3, 572); return;
                    }
                }
                if (CanPlaySpell(*this, lock)) {
                    switch (hand[0].id) {
                    case 200: StartSpell(650, lock); return;
                    case 202: StartSpell(652, lock); return;
                    case 203:
                        StartSpell(603, lock);
                        SetSequence(2);
                        return;
                    case 204: StartSpell(654, lock); return;
                    case 205: StartSpell(655, lock); return;
                    case 210: StartSpell(660, lock); return;
                    case 213: StartSpell(663, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if (skill_commands & k623C) {
                    if (skill_levels[11] >= 1 && TrySkill(*this, lock, 3, 573)) return;
                    if (DefaultSkill(*this, 3) && TrySkill(*this, lock, 3, 563)) return;
                }
                if (skill_commands & k623B) {
                    if (skill_levels[11] >= 1 && TrySkill(*this, lock, 3, 572)) return;
                    if (DefaultSkill(*this, 3) && TrySkill(*this, lock, 3, 562)) return;
                }
                if (skill_commands & k236C) {
                    if (skill_levels[8] >= 1 && TrySkill(*this, lock, 0, 512)) return;
                    if (DefaultSkill(*this, 0) && TrySkill(*this, lock, 0, 503)) return;
                }
                if (skill_commands & k236B) {
                    if (skill_levels[8] >= 1 && TrySkill(*this, lock, 0, 512)) return;
                    if (DefaultSkill(*this, 0) && TrySkill(*this, lock, 0, 502)) return;
                }
                if (skill_commands & k214C) {
                    if (skill_levels[9] >= 1 && TrySkill(*this, lock, 1, 533)) return;
                    if (skill_levels[5] >= 2 && TrySkill(*this, lock, 1, 528)) return;
                }
                if (skill_commands & k214B) {
                    if (skill_levels[9] >= 1 && TrySkill(*this, lock, 1, 532)) return;
                    if (skill_levels[5] >= 2 && TrySkill(*this, lock, 1, 527)) return;
                }
                if ((skill_commands & k2N2C) && skill_levels[6] >= 1 &&
                    TrySkill(*this, lock, 2, 548)) return;
                if ((skill_commands & k2N2B) && skill_levels[6] >= 1 &&
                    TrySkill(*this, lock, 2, 547)) return;
            }
        }
    }
    if (TryStrikes(*this, lock, 60.0, 322, kRepeatBack | kRepeatCrouch | kAirDownForward)) return;
    ResolveShots(*this, lock, kForwardB | kAirForwardB);
}
