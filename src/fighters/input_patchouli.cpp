#include "fighters/patchouli.h"
#include "fighters/input_actions.h"

using namespace fighter_input;

namespace {

// Patchouli has five command columns. Cards 105 and 110 therefore share
// column zero with card 100.
__forceinline void PlayCard(Patchouli& p, short lock, int column, short action) {
    RecordSkill(p, column);
    p.UseFiveColumnSkill();
    p.StartSkill(action, lock);
}

__forceinline bool GroundSkill(Patchouli& p, short lock, int column, short base) {
    if (p.skill_levels[column + 10] >= 1 && TrySkill(p, lock, column, base + 10)) return true;
    if (p.skill_levels[column + 5] >= 1 && TrySkill(p, lock, column, base + 5)) return true;
    return TrySkill(p, lock, column, base);
}

} // namespace

void Patchouli::HandleInput() {
    const short lock = pattern->move_lock;
    if (!BeginInput(*this, lock)) return;

    if (!timer_524) {
        if (IsGrounded()) {
            if (CardPressed(*this)) {
                if (TrySystemCard(lock)) return;
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 100: PlayCard(*this, lock, 0, 500); return;
                    case 101: PlayCard(*this, lock, 1, 520); return;
                    case 102: PlayCard(*this, lock, 2, 540); return;
                    case 103: PlayCard(*this, lock, 3, 560); return;
                    case 104: PlayCard(*this, lock, 4, 580); return;
                    case 105: PlayCard(*this, lock, 0, 505); return;
                    case 106: PlayCard(*this, lock, 1, 525); return;
                    case 107: PlayCard(*this, lock, 2, 545); return;
                    case 108: PlayCard(*this, lock, 3, 565); return;
                    case 109: PlayCard(*this, lock, 4, 585); return;
                    case 110: PlayCard(*this, lock, 0, 510); return;
                    case 111: PlayCard(*this, lock, 1, 530); return;
                    case 112: PlayCard(*this, lock, 2, 550); return;
                    case 113: PlayCard(*this, lock, 3, 570); return;
                    case 114: PlayCard(*this, lock, 4, 590); return;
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
                    case 210: StartSpell(610, lock); return;
                    case 211: StartSpell(611, lock); return;
                    case 212: StartSpell(612, lock); return;
                    case 213: StartSpell(613, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k623C) && GroundSkill(*this, lock, 2, 541)) return;
                if ((skill_commands & k623B) && GroundSkill(*this, lock, 2, 540)) return;
                if (skill_commands & k421C) {
                    if (skill_levels[14] >= 1 && TrySkill(*this, lock, 4, 591)) return;
                    if (skill_levels[9] >= 1 && TrySkill(*this, lock, 4, 585)) return;
                    if (TrySkill(*this, lock, 4, 581)) return;
                }
                if ((skill_commands & k421B) && GroundSkill(*this, lock, 4, 580)) return;
                if ((skill_commands & k236C) && GroundSkill(*this, lock, 0, 501)) return;
                if ((skill_commands & k236B) && GroundSkill(*this, lock, 0, 500)) return;
                if ((skill_commands & k214C) && GroundSkill(*this, lock, 3, 561)) return;
                if ((skill_commands & k214B) && GroundSkill(*this, lock, 3, 560)) return;
                if ((skill_commands & k2N2C) && GroundSkill(*this, lock, 1, 521)) return;
                if ((skill_commands & k2N2B) && GroundSkill(*this, lock, 1, 520)) return;
            }
        } else {
            if (CardPressed(*this)) {
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 100: PlayCard(*this, lock, 0, 502); return;
                    case 105: PlayCard(*this, lock, 0, 507); return;
                    case 106: PlayCard(*this, lock, 1, 527); return;
                    case 107: PlayCard(*this, lock, 2, 547); return;
                    case 108: PlayCard(*this, lock, 3, 567); return;
                    case 111: PlayCard(*this, lock, 1, 532); return;
                    }
                }
                if (CanPlaySpell(*this, lock)) {
                    switch (hand[0].id) {
                    case 201: StartSpell(651, lock); return;
                    case 211: StartSpell(661, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k623C) && skill_levels[7] >= 1 &&
                    TrySkill(*this, lock, 2, 548)) return;
                if ((skill_commands & k623B) && skill_levels[7] >= 1 &&
                    TrySkill(*this, lock, 2, 547)) return;
                if (skill_commands & k236C) {
                    if (skill_levels[5] >= 1 && TrySkill(*this, lock, 0, 508)) return;
                    if (!skill_levels[5] && !skill_levels[10] && TrySkill(*this, lock, 0, 503)) return;
                }
                if (skill_commands & k236B) {
                    if (skill_levels[5] >= 1 && TrySkill(*this, lock, 0, 507)) return;
                    if (!skill_levels[5] && !skill_levels[10] && TrySkill(*this, lock, 0, 502)) return;
                }
                if ((skill_commands & k214C) && skill_levels[8] >= 1 &&
                    TrySkill(*this, lock, 3, 568)) return;
                if ((skill_commands & k214B) && skill_levels[8] >= 1 &&
                    TrySkill(*this, lock, 3, 567)) return;
                if (skill_commands & k2N2C) {
                    if (skill_levels[11] >= 1 && TrySkill(*this, lock, 1, 533)) return;
                    if (skill_levels[6] >= 1 && TrySkill(*this, lock, 1, 528)) return;
                }
                if (skill_commands & k2N2B) {
                    if (skill_levels[11] >= 1 && TrySkill(*this, lock, 1, 532)) return;
                    if (skill_levels[6] >= 1 && TrySkill(*this, lock, 1, 527)) return;
                }
            }
        }
    }
    if (TryStrikes(*this, lock, 120.0, 321, kAirDownForward)) return;
    ResolveShots(*this, lock, kForwardB | kBackB);
}
