#pragma once

#include "battle/cancel.h"

#include <math.h>

namespace fighter_input {

// Command bits set by CharacterEx::DecodeCommands.
enum Command {
    k236B = 2, k236C = 4,
    k214B = 0x20, k214C = 0x40,
    k623B = 0x200, k623C = 0x400,
    k421B = 0x2000, k421C = 0x4000,
    k2N2B = 0x20000000, k2N2C = 0x40000000
};

static __forceinline bool TryMovement(CharacterEx& p, short lock, unsigned jump,
                                    int back_sequence, bool wall_dash) {
    if (static_cast<bool>(p.OnGround() & !p.airborne)) {
        if (jump && lock >= 10 && p.TryHighJump()) return true;
        if (p.TryGuardEscape()) return true;
        if (p.TryJumpCancel(lock, jump)) return true;
        if (wall_dash ? p.TryWallDash(lock, jump) : p.TryDash(lock, jump)) return true;
    } else {
        if (p.TryAirGuardEscape()) return true;
        const int limit = 2 + (p.weather == Character::kExtraAirMove);
        if (p.TryAirDashForward(lock, jump, limit, 2)) return true;
        if (p.TryAirDashBack(lock, jump, limit, back_sequence)) return true;
        if (p.TryFlight(lock, jump, limit)) return true;
    }
    return false;
}

// Card cycling has priority even when the frame cannot cancel. A jump cancel
// alone permits movement and story cues (700..799), but blocks later attacks.
static __forceinline bool BeginInput(CharacterEx& p, short lock, int back_sequence = 2,
                                     bool wall_dash = false) {
    const unsigned cancel = p.attack_frame->frame_flags & CharacterFrameData::kCanCancel;
    const unsigned jump = p.attack_frame->frame_flags & CharacterFrameData::kCanJumpCancel;
    if (p.TryCycleCard()) return false;
    if (cancel || jump) {
        if (p.skill_commands >= Character::kStoryIdle && p.skill_commands < 800) {
            p.SetAction(static_cast<short>(p.skill_commands));
            p.ResetInputHistory();
            return false;
        }
    }
    if ((cancel || jump) && TryMovement(p, lock, jump, back_sequence, wall_dash)) return false;
    return !p.grayscale_time && cancel;
}

static __forceinline bool CardPressed(CharacterEx& p) {
    return ((p.input.buttons[5] > 0 && p.input.buttons[5] < 3) || p.buffered.buttons[5] > 0) &&
           p.CanUseCard(0) && !p.card_dash;
}

static __forceinline bool CanPlaySkill(CharacterEx& p, short lock) {
    return p.hand[0].id >= Character::kFirstSkillCard &&
           p.hand[0].id <= Character::kLastSkillCard && lock <= 50 &&
           ((p.action > Character::kLastNormal && p.collision != Character::kParried &&
             p.collision != Character::kNoContact) || p.action < Character::kFirstSkill);
}

static __forceinline bool CanPlaySpell(CharacterEx& p, short lock) {
    return lock <= 100 && p.hand[0].id >= Character::kFirstSpellCard &&
           p.hand[0].id <= 299 && !p.input.horizontal && CanCancelAction(p);
}

// Each command column contributes to the chain at most once, even when
// another variant in the same column is unlocked.
static __forceinline void RecordSkill(CharacterEx& p, int column) {
    if (!p.skill_used[column]) {
        ++p.skill_chain_count;
        p.skill_used[column] = 1;
    }
    p.ReduceSkillWeather();
}

static __forceinline void PlaySkill(CharacterEx& p, short lock, int column, short id) {
    RecordSkill(p, column);
    p.UseFourColumnSkill();
    p.StartSkill(id, lock);
}

static __forceinline bool TryGroundSkillCard(CharacterEx& p, short lock) {
    if (!CanPlaySkill(p, lock)) return false;
    switch (p.hand[0].id) {
    case 100: PlaySkill(p, lock, 0, 500); return true;
    case 101: PlaySkill(p, lock, 1, 520); return true;
    case 102: PlaySkill(p, lock, 2, 540); return true;
    case 103: PlaySkill(p, lock, 3, 560); return true;
    case 104: PlaySkill(p, lock, 0, 505); return true;
    case 105: PlaySkill(p, lock, 1, 525); return true;
    case 106: PlaySkill(p, lock, 2, 545); return true;
    case 107: PlaySkill(p, lock, 3, 565); return true;
    case 108: PlaySkill(p, lock, 0, 510); return true;
    case 109: PlaySkill(p, lock, 1, 530); return true;
    case 110: PlaySkill(p, lock, 2, 550); return true;
    case 111: PlaySkill(p, lock, 3, 570); return true;
    }
    return false;
}

// Some air and C variants use the lock of the corresponding ground or B move.
static __forceinline bool TrySkill(CharacterEx& p, short lock, int column,
                               short id, short lock_id) {
    if (lock <= p.ActionLock(lock_id) ||
        (p.action >= 500 && p.action <= Character::kLastSkill && !p.skill_used[column])) {
        RecordSkill(p, column);
        p.StartSkill(id, lock);
        return true;
    }
    return false;
}

static __forceinline bool TrySkill(CharacterEx& p, short lock, int column, short id) {
    return TrySkill(p, lock, column, id, id);
}

// For each column the two learned skills are tried in reverse card order.
// Their actions start five and ten slots after the default skill.
static __forceinline bool TryVariants(CharacterEx& p, short lock, int column, short base) {
    if (p.skill_levels[column + 8] >= 1 && TrySkill(p, lock, column, base + 10)) return true;
    if (p.skill_levels[column + 4] >= 1 && TrySkill(p, lock, column, base + 5)) return true;
    return TrySkill(p, lock, column, base);
}

static __forceinline bool DefaultSkill(const CharacterEx& p, int column) {
    return !p.skill_levels[column + 4] && !p.skill_levels[column + 8];
}

// A few fighters support every ground spell card from 200 through 219.
static __forceinline bool TryAllGroundSpells(CharacterEx& p, short lock) {
    if (!CanPlaySpell(p, lock)) return false;
    switch (p.hand[0].id) {
    case 200: p.StartSpell(600, lock); return true;
    case 201: p.StartSpell(601, lock); return true;
    case 202: p.StartSpell(602, lock); return true;
    case 203: p.StartSpell(603, lock); return true;
    case 204: p.StartSpell(604, lock); return true;
    case 205: p.StartSpell(605, lock); return true;
    case 206: p.StartSpell(606, lock); return true;
    case 207: p.StartSpell(607, lock); return true;
    case 208: p.StartSpell(608, lock); return true;
    case 209: p.StartSpell(609, lock); return true;
    case 210: p.StartSpell(610, lock); return true;
    case 211: p.StartSpell(611, lock); return true;
    case 212: p.StartSpell(612, lock); return true;
    case 213: p.StartSpell(613, lock); return true;
    case 214: p.StartSpell(614, lock); return true;
    case 215: p.StartSpell(615, lock); return true;
    case 216: p.StartSpell(616, lock); return true;
    case 217: p.StartSpell(617, lock); return true;
    case 218: p.StartSpell(618, lock); return true;
    case 219: p.StartSpell(619, lock); return true;
    }
    return false;
}

// The buffer captures a new press on the first frame. The second frame of
// a hold and the release of a one- or two-frame press also count.
static __forceinline bool AttackPressed(const Character& p, int button) {
    return (p.released[button] > 0 && p.released[button] < 3) ||
           p.input.buttons[button] == 2 || p.buffered.buttons[button] > 0;
}

static __forceinline bool Forward(const Character& p) {
    return p.input.horizontal * p.direction > 0 || p.buffered.horizontal * p.direction > 0;
}

static __forceinline bool Back(const Character& p) {
    return p.input.horizontal * p.direction < 0 || p.buffered.horizontal * p.direction < 0;
}

static __forceinline bool Down(const Character& p) {
    return p.input.vertical > 0 || p.buffered.vertical > 0;
}

static __forceinline bool Up(const Character& p) {
    return p.input.vertical < 0 || p.buffered.vertical < 0;
}

static __forceinline void Attack(CharacterEx& p, short id) {
    p.rotation.z = 0;
    p.SetAction(id);
    p.ResetInputBuffer();
}

static __forceinline bool CanShoot(CharacterEx& p, short lock, short id) {
    return p.spirit >= Character::kOrbCapacity && lock <= p.ActionLock(id);
}

// The attack IDs encode standing, crouching and air variants. Keep the
// down-forward test before down even when both select the same action.
// The game checks the target action lock separately for each direction.
enum StrikeOption {
    kRepeatBack = 1,
    kRepeatCrouch = 2,
    kAirDownForward = 4,
    kRequireAttack = 8,
    kDirectionalCombo = 16,
    kSkipFirstCombo = 32,
    kFacingRelativeUp = 64,
    kRemiliaChain = 128
};

static __forceinline bool FinishDirectionalCombo(CharacterEx& p) {
    if (p.input.vertical > 0 || p.buffered.vertical > 0) {
        Attack(p, 324);
        return true;
    }
    if (!p.input.vertical && Forward(p)) {
        Attack(p, 323);
        return true;
    }
    Attack(p, 322);
    return true;
}

// Range is a parameter so the comparison keeps the original floating-point
// precision. Some fighters use a double constant and others use a float.
template <class Range>
static __forceinline bool TryGroundChain(CharacterEx& p, short lock, Range range,
                                       int last_combo, unsigned options) {
    if (CanCancelAction(p) && p.input.vertical >= 0 && Back(p) &&
        (lock <= p.ActionLock(330) || ((options & kRepeatBack) && p.action == 330))) {
        Attack(p, 330);
        return true;
    }
    if ((!(options & kRequireAttack) || p.action > Character::kLastNormal) &&
        p.collision != Character::kNoContact && p.collision != Character::kParried) {
        if (last_combo >= 323 && p.action == 322) {
            Attack(p, 323);
            return true;
        }
        if (last_combo >= 322 && p.action == 321 &&
            (!(options & kRemiliaChain) || p.frame >= 8)) {
            if (options & kDirectionalCombo) return FinishDirectionalCombo(p);
            Attack(p, 322);
            return true;
        }
        if (p.action == 320) {
            Attack(p, 321);
            return true;
        }
        if (p.action == 300) {
            Attack(p, (options & kSkipFirstCombo) ? 321 : 320);
            return true;
        }
    }
    if (fabs(p.position.x - p.opponent->position.x) > range && lock <= p.ActionLock(301) &&
        CanCancelAction(p)) {
        Attack(p, 301);
        return true;
    }
    if (lock <= p.ActionLock(300) && CanCancelAction(p)) {
        Attack(p, 300);
        return true;
    }
    return false;
}

static __forceinline bool TryAirStrike(CharacterEx& p, short lock, unsigned options) {
    if (!CanCancelAction(p)) return false;
    if (Up(p) && ((options & kFacingRelativeUp) ?
        p.direction * p.input.horizontal == 0 : !p.input.horizontal) &&
        lock <= p.ActionLock(309)) {
        Attack(p, 309);
        return true;
    }
    if ((options & kAirDownForward) && Down(p) && Forward(p) &&
        lock <= p.ActionLock(308)) {
        Attack(p, 308);
        return true;
    }
    if (Down(p) && lock <= p.ActionLock(308)) {
        Attack(p, 308);
        return true;
    }
    if (!p.input.vertical && Forward(p) && lock <= p.ActionLock(307)) {
        Attack(p, 307);
        return true;
    }
    if ((options & kRemiliaChain) && p.action == 306) {
        Attack(p, 325);
        return true;
    }
    if (lock <= p.ActionLock(306) && CanCancelAction(p)) {
        Attack(p, 306);
        return true;
    }
    return false;
}

template <class Range>
static __forceinline bool TryStrikes(CharacterEx& p, short lock, Range range,
                                   int last_combo, unsigned options = 0) {
    if (AttackPressed(p, 0)) {
        if (p.IsGrounded()) {
            if (!(options & kRemiliaChain) && p.action == Character::kDashForward &&
                !p.input.vertical && Forward(p) && lock <= p.ActionLock(305)) {
                Attack(p, 305);
                return true;
            }
            if (CanCancelAction(p)) {
                if (Down(p) && Forward(p) && lock <= p.ActionLock(304)) {
                    Attack(p, 304);
                    return true;
                }
                // VC8 places the repeatable crouch after the forward strike
                // when the two lock policies are spelled out separately.
                if (!(options & kRepeatCrouch)) {
                    if (Down(p) && lock <= p.ActionLock(303)) {
                        Attack(p, 303);
                        return true;
                    }
                } else if ((p.input.vertical > 0 || p.buffered.vertical > 0) &&
                           (lock <= p.ActionLock(303) || p.action == 303)) {
                    Attack(p, 303);
                    return true;
                }
                if (!p.input.vertical && Forward(p) && lock <= p.ActionLock(302)) {
                    Attack(p, 302);
                    return true;
                }
            }
            if (TryGroundChain(p, lock, range, last_combo, options)) return true;
        } else if (TryAirStrike(p, lock, options)) {
            return true;
        }
    }
    return false;
}

enum ShotOption {
    kForwardB = 1,
    kAirForwardB = 2,
    kNoAirDownC = 4,
    kAllowUpForwardB = 8,
    kUseInitialCancelC = 16,
    kAirNeutralBFirst = 32, // Sakuya checks forward + B before down + B.
    kRecordBackC = 64, // Suika also uses action 414 for down + C.
    kBackB = 128, // Separate back shots on the ground and in the air.
    kDownBackC = 256,
    kForwardC = 512, // Used by the fighters in input_locked_shots.h.
    kNoDashShots = 1024
};

static __forceinline bool TryGroundB(CharacterEx& p, short lock, unsigned options) {
    if (!(options & kNoDashShots) && p.action == Character::kDashForward &&
        !p.input.vertical && Forward(p)) {
        Attack(p, 408);
        return true;
    }
    if (CanCancelAction(p)) {
        if (Down(p) && Forward(p) && CanShoot(p, lock, 402)) {
            Attack(p, 402);
            return true;
        }
        if (Down(p) && CanShoot(p, lock, 402)) {
            Attack(p, 402);
            return true;
        }
        if ((options & kBackB) && !p.input.vertical && Back(p) && CanShoot(p, lock, 407)) {
            Attack(p, 407);
            return true;
        }
        const short forward = (options & kForwardB) ? 401 : 400;
        if (!p.input.vertical && Forward(p) && CanShoot(p, lock, forward)) {
            Attack(p, forward);
            return true;
        }
        if (CanShoot(p, lock, 400) && CanCancelAction(p)) {
            Attack(p, 400);
            return true;
        }
    }
    return false;
}

static __forceinline bool TryBShot(CharacterEx& p, short lock, unsigned options = 0) {
    if (AttackPressed(p, 1)) {
        if (p.IsGrounded()) {
            if (TryGroundB(p, lock, options)) return true;
        } else if (CanCancelAction(p)) {
            if ((options & kAirNeutralBFirst) && !p.input.vertical && Forward(p) &&
                CanShoot(p, lock, 404)) {
                Attack(p, 404);
                return true;
            }
            if (Down(p) && CanShoot(p, lock, 406)) {
                Attack(p, 406);
                return true;
            }
            if ((options & kBackB) && !p.input.vertical && Back(p) && CanShoot(p, lock, 409)) {
                Attack(p, 409);
                return true;
            }
            if ((options & kAirForwardB) &&
                ((options & kAllowUpForwardB) ? p.input.vertical <= 0 : !p.input.vertical) &&
                Forward(p) && CanShoot(p, lock, 405)) {
                Attack(p, 405);
                return true;
            }
            if (CanShoot(p, lock, 404) && CanCancelAction(p)) {
                Attack(p, 404);
                return true;
            }
        }
    }
    return false;
}

static __forceinline void ResolveCShot(CharacterEx& p, short lock, unsigned options) {
    if (AttackPressed(p, 2)) {
        if (p.IsGrounded()) {
            if (!(options & kNoDashShots) && p.action == Character::kDashForward &&
                !p.input.vertical && Forward(p)) {
                Attack(p, 418);
                return;
            }
            if (CanCancelAction(p)) {
                if (Down(p) && Forward(p) && CanShoot(p, lock, 412)) {
                    Attack(p, 412);
                    return;
                }
                if (Down(p) && CanShoot(p, lock, 412)) {
                    Attack(p, 412);
                    return;
                }
                if (!p.input.vertical && Forward(p) && CanShoot(p, lock, 411)) {
                    Attack(p, 411);
                    return;
                }
                if (CanShoot(p, lock, 410) &&
                    ((options & kUseInitialCancelC) || CanCancelAction(p))) {
                    p.rotation.z = 0;
                    // Suika samples back after starting 410, but before
                    // starting the corresponding neutral air shot.
                    p.SetAction(410);
                    if (options & kRecordBackC)
                        p.action_data[0] = p.direction * p.input.horizontal < 0;
                    p.ResetInputBuffer();
                    return;
                }
            }
        } else {
            if (CanCancelAction(p)) {
                if (p.input.vertical <= 0 && Forward(p) && CanShoot(p, lock, 415)) {
                    Attack(p, 415);
                    return;
                }
                const short down = (options & kRecordBackC) ? 414 : 416;
                if (!(options & kNoAirDownC) && p.input.vertical > 0) {
                    if ((options & kDownBackC) && p.direction * p.input.horizontal < 0) {
                        if (CanShoot(p, lock, 417)) {
                            Attack(p, 417);
                            return;
                        }
                    } else if (CanShoot(p, lock, down)) {
                        Attack(p, down);
                        return;
                    }
                }
            }
            if (CanShoot(p, lock, 414) && CanCancelAction(p)) {
                p.rotation.z = 0;
                if (options & kRecordBackC)
                    p.action_data[0] = p.direction * p.input.horizontal < 0;
                p.SetAction(414);
                p.ResetInputBuffer();
                return;
            }
        }
    }
}

static __forceinline void ResolveShots(CharacterEx& p, short lock, unsigned options = 0) {
    if (!TryBShot(p, lock, options)) ResolveCShot(p, lock, options);
}

} // namespace fighter_input
