#include "fighters/sakuya.h"
#include "fighters/input_actions.h"

using namespace fighter_input;

void Sakuya::HandleInput() {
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
                    case 210: StartSpell(610, lock); return;
                    case 211: StartSpell(611, lock); return;
                    case 212: StartSpell(612, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if (skill_commands & k623C) {
                    if (skill_levels[8] >= 1 &&
                        (lock <= ActionLock(510) ||
                         (action >= 500 && action <= kLastSkill && !skill_used[0]))) {
                        RecordSkill(*this, 0);
                        if (unknown_894[3] > 0) {
                            StartSkill(511, lock);
                        } else {
                            StartSkill(510, lock);
                        }
                        return;
                    }
                    if (skill_levels[4] >= 1 && TrySkill(*this, lock, 0, 506)) return;
                    if (TrySkill(*this, lock, 0, 501)) return;
                }
                if ((skill_commands & k623B) && TryVariants(*this, lock, 0, 500)) return;
                if ((skill_commands & k236C) && TryVariants(*this, lock, 2, 541)) return;
                if ((skill_commands & k236B) && TryVariants(*this, lock, 2, 540)) return;
                if ((skill_commands & k214C) && TryVariants(*this, lock, 1, 521)) return;
                if ((skill_commands & k214B) && TryVariants(*this, lock, 1, 520)) return;
                if ((skill_commands & k2N2C) && TryVariants(*this, lock, 3, 561)) return;
                if ((skill_commands & k2N2B) && TryVariants(*this, lock, 3, 560)) return;
            }
        } else {
            if (CardPressed(*this)) {
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 100: PlaySkill(*this, lock, 0, 502); return;
                    case 102: PlaySkill(*this, lock, 2, 542); return;
                    case 103: PlaySkill(*this, lock, 3, 562); return;
                    case 106: PlaySkill(*this, lock, 2, 547); return;
                    case 107: PlaySkill(*this, lock, 3, 567); return;
                    case 110: PlaySkill(*this, lock, 2, 552); return;
                    }
                }
                if (CanPlaySpell(*this, lock)) {
                    switch (hand[0].id) {
                    case 203: StartSpell(653, lock); return;
                    case 206: StartSpell(656, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k623C) && DefaultSkill(*this, 0) &&
                    TrySkill(*this, lock, 0, 503)) return;
                if ((skill_commands & k623B) && DefaultSkill(*this, 0) &&
                    TrySkill(*this, lock, 0, 502)) return;
                if ((skill_commands & k236C) && TryVariants(*this, lock, 2, 543)) return;
                if ((skill_commands & k236B) && TryVariants(*this, lock, 2, 542)) return;
                if (skill_commands & k2N2C) {
                    if (skill_levels[7] >= 1 && TrySkill(*this, lock, 3, 568)) return;
                    if (skill_levels[3] >= 1 && TrySkill(*this, lock, 3, 563)) return;
                }
                if (skill_commands & k2N2B) {
                    if (skill_levels[7] >= 1 && TrySkill(*this, lock, 3, 567)) return;
                    if (skill_levels[3] >= 1 && TrySkill(*this, lock, 3, 562)) return;
                }
            }
        }
    }
    if (TryStrikes(*this, lock, 90, 322, kRepeatBack | kAirDownForward)) return;
    ResolveShots(*this, lock, kForwardB | kAirNeutralBFirst);
}
