#include "fighters/tenshi.h"
#include "fighters/input_actions.h"

using namespace fighter_input;

namespace {

__forceinline bool GroundDoubleDown(Tenshi& p, short lock, short base) {
    if (p.skill_levels[9] >= 1 && TrySkill(p, lock, 1, base + 10)) return true;
    // A locked follow-up falls through to 525 before the base move.
    if (p.unknown_91a > 0) {
        if (p.skill_levels[5] >= 1 && TrySkill(p, lock, 1, base + 6)) return true;
    }
    if (p.skill_levels[5] >= 1 && TrySkill(p, lock, 1, 525)) {
        return true;
    }
    return TrySkill(p, lock, 1, base);
}

} // namespace

void Tenshi::HandleInput() {
    const short lock = pattern->move_lock;
    if (!BeginInput(*this, lock)) return;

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
                    case 105:
                        RecordSkill(*this, 1);
                        UseFourColumnSkill();
                        if (unknown_91a > 0) {
                            StartSkill(527, lock);
                        } else {
                            StartSkill(525, lock);
                        }
                        return;
                    case 106: PlaySkill(*this, lock, 2, 545); return;
                    case 107: PlaySkill(*this, lock, 3, 565); return;
                    case 108: PlaySkill(*this, lock, 0, 510); return;
                    case 109: PlaySkill(*this, lock, 1, 530); return;
                    case 110: PlaySkill(*this, lock, 2, 550); return;
                    case 111: PlaySkill(*this, lock, 3, 570); return;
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
                    case 209: StartSpell(609, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k623C) && TryVariants(*this, lock, 3, 561)) return;
                if ((skill_commands & k623B) && TryVariants(*this, lock, 3, 560)) return;
                if ((skill_commands & k236C) && TryVariants(*this, lock, 2, 541)) return;
                if ((skill_commands & k236B) && TryVariants(*this, lock, 2, 540)) return;
                if ((skill_commands & k214C) && TryVariants(*this, lock, 0, 501)) return;
                if ((skill_commands & k214B) && TryVariants(*this, lock, 0, 500)) return;
                if ((skill_commands & k2N2C) && GroundDoubleDown(*this, lock, 521)) return;
                if ((skill_commands & k2N2B) && GroundDoubleDown(*this, lock, 520)) return;
            }
        } else {
            if (CardPressed(*this)) {
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 100: PlaySkill(*this, lock, 0, 502); return;
                    case 101: PlaySkill(*this, lock, 1, 522); return;
                    case 102: PlaySkill(*this, lock, 2, 542); return;
                    case 105:
                        if (unknown_91a) {
                            PlaySkill(*this, lock, 1, 528);
                            return;
                        }
                        break;
                    case 106: PlaySkill(*this, lock, 2, 547); return;
                    case 111:
                        if (!unknown_92c) {
                            PlaySkill(*this, lock, 3, 572);
                            return;
                        }
                        break;
                    }
                }
                if (CanPlaySpell(*this, lock)) {
                    switch (hand[0].id) {
                    case 207: StartSpell(657, lock); return;
                    case 209: StartSpell(659, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k623C) && !unknown_92c && skill_levels[11] >= 1 &&
                    TrySkill(*this, lock, 3, 573)) return;
                if ((skill_commands & k623B) && !unknown_92c && skill_levels[11] >= 1 &&
                    TrySkill(*this, lock, 3, 572)) return;
                if ((skill_commands & k214C) && skill_levels[0] >= 1 &&
                    TrySkill(*this, lock, 0, 503)) return;
                if ((skill_commands & k214B) && skill_levels[0] >= 1 &&
                    TrySkill(*this, lock, 0, 502, 500)) return;
                if (skill_commands & k236C) {
                    if (skill_levels[6] >= 1 && TrySkill(*this, lock, 2, 548)) return;
                    if (skill_levels[2] >= 1 && DefaultSkill(*this, 2) &&
                        TrySkill(*this, lock, 2, 543)) return;
                }
                if (skill_commands & k236B) {
                    if (skill_levels[6] >= 1 && TrySkill(*this, lock, 2, 547)) return;
                    if (skill_levels[2] >= 1 && DefaultSkill(*this, 2) &&
                        TrySkill(*this, lock, 2, 542)) return;
                }
                if (skill_commands & k2N2C) {
                    if (unknown_91a > 0 && skill_levels[5] >= 1 &&
                        TrySkill(*this, lock, 1, 529)) return;
                    if (skill_levels[1] >= 1 && TrySkill(*this, lock, 1, 523)) return;
                }
                if (skill_commands & k2N2B) {
                    if (unknown_91a > 0 && skill_levels[5] >= 1 &&
                        TrySkill(*this, lock, 1, 528)) return;
                    if (skill_levels[1] >= 1 && TrySkill(*this, lock, 1, 522)) return;
                }
            }
        }
    }
    if (TryStrikes(*this, lock, 140, 321)) return;
    ResolveShots(*this, lock, kForwardB | kAirForwardB | kUseInitialCancelC);
}
