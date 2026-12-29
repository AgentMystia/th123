#include "fighters/yuyuko.h"
#include "fighters/input_actions.h"

using namespace fighter_input;

void Yuyuko::HandleInput() {
    const short lock = pattern->move_lock;
    if (!BeginInput(*this, lock, 1)) return;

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
                    case 219: StartSpell(619, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if (skill_commands & k623C) {
                    if (skill_levels[11] >= 1 && TrySkill(*this, lock, 3, 571, 570)) return;
                    if (skill_levels[7] >= 1 && TrySkill(*this, lock, 3, 566)) return;
                    if (TrySkill(*this, lock, 3, 561)) return;
                }
                if ((skill_commands & k623B) && TryVariants(*this, lock, 3, 560)) return;
                if ((skill_commands & k421C) && TryVariants(*this, lock, 2, 541)) return;
                if ((skill_commands & k421B) && TryVariants(*this, lock, 2, 540)) return;
                if ((skill_commands & k214C) && TryVariants(*this, lock, 0, 501)) return;
                if ((skill_commands & k214B) && TryVariants(*this, lock, 0, 500)) return;
                if (skill_commands & k236C) {
                    if (skill_levels[9] >= 1 && TrySkill(*this, lock, 1, 531)) return;
                    if (skill_levels[5] >= 1 && TrySkill(*this, lock, 1, 525)) return;
                    if (DefaultSkill(*this, 1) && TrySkill(*this, lock, 1, 521)) return;
                }
                if (skill_commands & k236B) {
                    if (skill_levels[9] >= 1 && TrySkill(*this, lock, 1, 530)) return;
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
                    case 102: PlaySkill(*this, lock, 2, 542); return;
                    case 104: PlaySkill(*this, lock, 0, 507); return;
                    case 108: PlaySkill(*this, lock, 0, 512); return;
                    }
                }
                if (CanPlaySpell(*this, lock)) {
                    switch (hand[0].id) {
                    case 201: StartSpell(651, lock); return;
                    case 206: StartSpell(656, lock); return;
                    case 207: StartSpell(657, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k421C) && skill_levels[2] >= 1 &&
                    TrySkill(*this, lock, 2, 543, 541)) return;
                if ((skill_commands & k421B) && skill_levels[2] >= 1 &&
                    TrySkill(*this, lock, 2, 542, 540)) return;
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
