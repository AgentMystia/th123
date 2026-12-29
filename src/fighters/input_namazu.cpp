#include "fighters/namazu.h"
#include "fighters/input_actions.h"

using namespace fighter_input;

void Namazu::HandleInput() {
    const short lock = pattern->move_lock;
    if (!BeginInput(*this, lock, 1)) return;

    if (!timer_524) {
        if (IsGrounded()) {
            if (CardPressed(*this)) {
                if (TrySystemCard(lock)) return;
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 100: PlaySkill(*this, lock, 0, 500); return;
                    case 101: PlaySkill(*this, lock, 1, 520); return;
                    case 102: PlaySkill(*this, lock, 2, 540); return;
                    case 103: PlaySkill(*this, lock, 3, 560); return;
                    case 104: PlaySkill(*this, lock, 0, 505); return;
                    case 105: PlaySkill(*this, lock, 1, 525); return;
                    case 106: PlaySkill(*this, lock, 2, 545); return;
                    case 107: PlaySkill(*this, lock, 3, 565); return;
                    case 108: PlaySkill(*this, lock, 0, 510); return;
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
                    }
                }
            }
            if (CanUseSkill()) {
                if (skill_commands & k623C) {
                    if (skill_levels[7] >= 1 && TrySkill(*this, lock, 3, 566)) return;
                    if (TrySkill(*this, lock, 3, 561)) return;
                }
                if (skill_commands & k623B) {
                    if (skill_levels[7] >= 1 && TrySkill(*this, lock, 3, 565)) return;
                    if (TrySkill(*this, lock, 3, 560)) return;
                }
                if (skill_commands & k421C) {
                    if (skill_levels[6] >= 1 && TrySkill(*this, lock, 2, 546)) return;
                    if (TrySkill(*this, lock, 2, 541)) return;
                }
                if (skill_commands & k421B) {
                    if (skill_levels[6] >= 1 && TrySkill(*this, lock, 2, 545)) return;
                    if (TrySkill(*this, lock, 2, 540)) return;
                }
                if ((skill_commands & k214C) && TryVariants(*this, lock, 0, 501)) return;
                if ((skill_commands & k214B) && TryVariants(*this, lock, 0, 500)) return;
                if (skill_commands & k236C) {
                    if (skill_levels[5] >= 1 && TrySkill(*this, lock, 1, 525)) return;
                    if (DefaultSkill(*this, 1) && TrySkill(*this, lock, 1, 521)) return;
                }
                if (skill_commands & k236B) {
                    if (skill_levels[5] >= 1 && TrySkill(*this, lock, 1, 525)) return;
                    if (DefaultSkill(*this, 1) && TrySkill(*this, lock, 1, 520)) return;
                }
            }
        } else {
            if (CardPressed(*this)) {
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 100: PlaySkill(*this, lock, 0, 502); return;
                    case 101: PlaySkill(*this, lock, 1, 522); return;
                    case 104: PlaySkill(*this, lock, 0, 507); return;
                    case 108: PlaySkill(*this, lock, 0, 512); return;
                    }
                }
                if (CanPlaySpell(*this, lock)) {
                    switch (hand[0].id) {
                    case 201: StartSpell(651, lock); return;
                    case 207: StartSpell(657, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k214C) && TryVariants(*this, lock, 0, 503)) return;
                if ((skill_commands & k214B) && TryVariants(*this, lock, 0, 502)) return;
                if ((skill_commands & k236C) && DefaultSkill(*this, 1) &&
                    TrySkill(*this, lock, 1, 523)) return;
                if ((skill_commands & k236B) && DefaultSkill(*this, 1) &&
                    TrySkill(*this, lock, 1, 522)) return;
            }
        }
    }
    if (TryStrikes(*this, lock, 180, 321)) return;
    ResolveShots(*this, lock);
}
