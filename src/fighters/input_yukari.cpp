#include "fighters/yukari.h"
#include "fighters/input_locked_shots.h"

using namespace fighter_input;

namespace {

// The B version places another object. C requires an existing one.
__forceinline bool Try421B(Yukari& p, short lock, short id) {
    const char level = p.skill_levels[11];
    short limit = 1;
    if (level >= 2) limit = 2;
    if (level >= 4) limit = 3;
    return p.skill_111_count < limit && level >= 1 && TrySkill(p, lock, 3, id);
}

__forceinline bool Try421C(Yukari& p, short lock, short id) {
    return p.skill_111_count > 0 && p.skill_levels[11] >= 1 && TrySkill(p, lock, 3, id);
}

__forceinline bool Try106(Yukari& p, short lock, short id) {
    return p.skill_106_count <= 1 && p.skill_levels[6] >= 1 && TrySkill(p, lock, 2, id);
}

} // namespace

void Yukari::HandleInput() {
    const short lock = pattern->move_lock;
    if (!BeginInput(*this, lock, 2, true)) return;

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
                    case 106:
                        if (skill_106_count <= 1) {
                            PlaySkill(*this, lock, 2, 545);
                            return;
                        }
                        break;
                    case 107: PlaySkill(*this, lock, 3, 565); return;
                    case 108: PlaySkill(*this, lock, 0, 510); return;
                    case 109: PlaySkill(*this, lock, 1, 530); return;
                    case 110: PlaySkill(*this, lock, 2, 550); return;
                    case 111:
                        if (skill_111_count < 3) {
                            PlaySkill(*this, lock, 3, 570);
                            return;
                        }
                        break;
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
                    case 215: StartSpell(615, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if (skill_commands & k421C) {
                    if (Try421C(*this, lock, 571)) return;
                    if (skill_levels[7] >= 1 && TrySkill(*this, lock, 3, 566)) return;
                    if (!skill_levels[11] && !skill_levels[7] && TrySkill(*this, lock, 3, 561)) return;
                }
                if (skill_commands & k421B) {
                    if (Try421B(*this, lock, 570)) return;
                    if (skill_levels[7] >= 1 && TrySkill(*this, lock, 3, 565)) return;
                    if (!skill_levels[11] && !skill_levels[7] && TrySkill(*this, lock, 3, 560)) return;
                }
                if ((skill_commands & k623C) && TryVariants(*this, lock, 1, 521)) return;
                if ((skill_commands & k623B) && TryVariants(*this, lock, 1, 520)) return;
                if (skill_commands & k214C) {
                    if (skill_levels[10] >= 1 && TrySkill(*this, lock, 2, 551)) return;
                    if (Try106(*this, lock, 546)) return;
                    if (DefaultSkill(*this, 2) && TrySkill(*this, lock, 2, 541)) return;
                }
                if (skill_commands & k214B) {
                    if (skill_levels[10] >= 1 && TrySkill(*this, lock, 2, 550)) return;
                    if (Try106(*this, lock, 545)) return;
                    if (DefaultSkill(*this, 2) && TrySkill(*this, lock, 2, 540)) return;
                }
                if (skill_commands & k236C) {
                    if (skill_levels[8] >= 1 && TrySkill(*this, lock, 0, 511)) return;
                    if (skill_levels[4] >= 1 && TrySkill(*this, lock, 0, 506)) return;
                    if (TrySkill(*this, lock, 0, 501, 500)) return;
                }
                if ((skill_commands & k236B) && TryVariants(*this, lock, 0, 500)) return;
            }
        } else {
            if (CardPressed(*this)) {
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 100: PlaySkill(*this, lock, 0, 502); return;
                    case 102: PlaySkill(*this, lock, 2, 542); return;
                    case 103: PlaySkill(*this, lock, 3, 562); return;
                    case 105: PlaySkill(*this, lock, 1, 527); return;
                    case 106:
                        if (skill_106_count <= 1) {
                            PlaySkill(*this, lock, 2, 547);
                            return;
                        }
                        break;
                    case 108: PlaySkill(*this, lock, 0, 512); return;
                    case 110: PlaySkill(*this, lock, 2, 552); return;
                    case 111:
                        if (skill_111_count < 3) {
                            PlaySkill(*this, lock, 3, 572);
                            return;
                        }
                        break;
                    }
                }
                if (CanPlaySpell(*this, lock)) {
                    switch (hand[0].id) {
                    case 206: StartSpell(656, lock); return;
                    case 207: StartSpell(657, lock); return;
                    case 208: StartSpell(658, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k623C) && skill_levels[5] >= 1 &&
                    TrySkill(*this, lock, 1, 528)) return;
                if ((skill_commands & k623B) && skill_levels[5] >= 1 &&
                    TrySkill(*this, lock, 1, 527)) return;
                if (skill_commands & k421C) {
                    if (Try421C(*this, lock, 573)) return;
                    if (DefaultSkill(*this, 3) && TrySkill(*this, lock, 3, 563)) return;
                }
                if (skill_commands & k421B) {
                    if (Try421B(*this, lock, 572)) return;
                    if (DefaultSkill(*this, 3) && TrySkill(*this, lock, 3, 562)) return;
                }
                if (skill_commands & k214C) {
                    if (skill_levels[10] >= 1 && TrySkill(*this, lock, 2, 553)) return;
                    if (Try106(*this, lock, 548)) return;
                }
                if (skill_commands & k214B) {
                    if (skill_levels[10] >= 1 && TrySkill(*this, lock, 2, 552)) return;
                    if (Try106(*this, lock, 547)) return;
                    if (skill_levels[2] >= 1 && DefaultSkill(*this, 2) &&
                        TrySkill(*this, lock, 2, 542)) return;
                }
                if (skill_commands & k236C) {
                    if (skill_levels[8] > 0 && TrySkill(*this, lock, 0, 513)) return;
                    if (DefaultSkill(*this, 0) && TrySkill(*this, lock, 0, 503, 500)) return;
                }
                if (skill_commands & k236B) {
                    if (skill_levels[8] > 0 && TrySkill(*this, lock, 0, 512)) return;
                    if (DefaultSkill(*this, 0) && TrySkill(*this, lock, 0, 502)) return;
                }
            }
        }
    }
    if (TryStrikes(*this, lock, 120.0, 322,
                   kRepeatBack | kRepeatCrouch | kRequireAttack | kFacingRelativeUp)) return;
    ResolveLockedShots(*this, lock, kForwardC);
}
