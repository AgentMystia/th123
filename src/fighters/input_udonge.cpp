#include "fighters/udonge.h"
#include "fighters/input_actions.h"

using namespace fighter_input;

namespace {

// Air 236 uses the second column for the lock check. It increments
// the counter and marks that column only when the first is free.
__forceinline bool TryAir236(Udonge& p, short lock, short id) {
    if (p.skill_levels[4] >= 1 &&
        (lock <= p.ActionLock(id) ||
         (p.action >= 500 && p.action <= Character::kLastSkill && !p.skill_used[1]))) {
        if (!p.skill_used[0]) {
            ++p.skill_chain_count;
            p.skill_used[1] = 1;
        }
        p.ReduceSkillWeather();
        p.StartSkill(id, lock);
        return true;
    }
    return false;
}

// Leave a copy of the current pose at the two later links in the A chain.
__forceinline void LeavePose(Udonge& p, float* pose, short id, float part) {
    p.rotation.z = 0;
    pose[0] = 0;
    pose[1] = static_cast<float>(p.frame);
    pose[2] = part;
    p.Spawn(848, p.position.x, p.position.y, p.direction, 1, pose, 3);
    p.SetAction(id);
    p.ResetInputBuffer();
    p.opacity = 0;
}

} // namespace

void Udonge::HandleInput() {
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
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k623C) && TryVariants(*this, lock, 2, 541)) return;
                if ((skill_commands & k623B) && TryVariants(*this, lock, 2, 540)) return;
                if ((skill_commands & k236C) && TryVariants(*this, lock, 0, 501)) return;
                if ((skill_commands & k236B) && TryVariants(*this, lock, 0, 500)) return;
                if ((skill_commands & k214C) && TryVariants(*this, lock, 1, 521)) return;
                if ((skill_commands & k214B) && TryVariants(*this, lock, 1, 520)) return;
                if ((skill_commands & k2N2C) && TryVariants(*this, lock, 3, 561)) return;
                if ((skill_commands & k2N2B) && TryVariants(*this, lock, 3, 560)) return;
            }
        } else {
            if (CardPressed(*this)) {
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 104: PlaySkill(*this, lock, 0, 507); return;
                    case 105: PlaySkill(*this, lock, 1, 527); return;
                    case 107: PlaySkill(*this, lock, 3, 567); return;
                    case 109: PlaySkill(*this, lock, 1, 532); return;
                    case 111:
                        if (skill_levels[11] >= 2 && !air_image_dash_used) {
                            PlaySkill(*this, lock, 3, 572);
                            return;
                        }
                        break;
                    }
                }
                if (CanPlaySpell(*this, lock)) {
                    switch (hand[0].id) {
                    case 200: StartSpell(650, lock); return;
                    case 202: StartSpell(652, lock); return;
                    case 205: StartSpell(655, lock); return;
                    }
                }
            }
            if (CanUseSkill()) {
                if ((skill_commands & k236C) && TryAir236(*this, lock, 508)) return;
                if ((skill_commands & k236B) && TryAir236(*this, lock, 507)) return;
                if (skill_commands & k214C) {
                    if (skill_levels[9] >= 1 && TrySkill(*this, lock, 1, 533)) return;
                    if (skill_levels[5] >= 1 && TrySkill(*this, lock, 1, 528)) return;
                }
                if (skill_commands & k214B) {
                    if (skill_levels[9] >= 1 && TrySkill(*this, lock, 1, 532)) return;
                    if (skill_levels[5] >= 1 && TrySkill(*this, lock, 1, 527)) return;
                }
                if (skill_commands & k2N2C) {
                    if (!air_image_dash_used && skill_levels[11] >= 3 &&
                        TrySkill(*this, lock, 3, 573)) return;
                    if (skill_levels[7] >= 1 && TrySkill(*this, lock, 3, 568)) return;
                }
                if (skill_commands & k2N2B) {
                    if (!air_image_dash_used && skill_levels[11] >= 3 &&
                        TrySkill(*this, lock, 3, 572)) return;
                    if (skill_levels[7] >= 1 && TrySkill(*this, lock, 3, 567)) return;
                }
            }
        }
    }
    if (AttackPressed(*this, 0)) {
        if (IsGrounded()) {
            if (action == Character::kDashForward && !input.vertical && Forward(*this) &&
                lock <= ActionLock(305)) {
                Attack(*this, 305);
                return;
            }
            if (CanCancelAction(*this)) {
                if (Down(*this) && Forward(*this) && lock <= ActionLock(304)) {
                    Attack(*this, 304);
                    return;
                }
                if ((input.vertical > 0 || buffered.vertical > 0) &&
                    (lock <= ActionLock(303) || action == 303)) {
                    Attack(*this, 303);
                    return;
                }
                if (!input.vertical && Forward(*this) && lock <= ActionLock(302)) {
                    Attack(*this, 302);
                    return;
                }
            }
            if (CanCancelAction(*this) && input.vertical >= 0 && Back(*this) &&
                (lock <= ActionLock(330) || action == 330)) {
                Attack(*this, 330);
                return;
            }
            if (collision != Character::kNoContact && collision != Character::kParried) {
                if (action == 321) {
                    float pose[3];
                    LeavePose(*this, pose, 322, 2);
                    return;
                }
                if (action == 320) {
                    float pose[3];
                    LeavePose(*this, pose, 321, 1);
                    return;
                }
                if (action == 300) {
                    Attack(*this, 320);
                    return;
                }
            }
            if (fabs(position.x - opponent->position.x) > 90 && lock <= ActionLock(301) &&
                CanCancelAction(*this)) {
                Attack(*this, 301);
                return;
            }
            if (lock <= ActionLock(300) && CanCancelAction(*this)) {
                Attack(*this, 300);
                return;
            }
        } else if (TryAirStrike(*this, lock, kAirDownForward)) {
            return;
        }
    }
    ResolveShots(*this, lock, kForwardB);
}
