#include "fighters/suwako.h"
#include "fighters/input_actions.h"
#include "core/random.h"

using namespace fighter_input;

namespace {

// This selector comes from the current animation frame. It may change
// between commands even when the player never leaves the ground.
enum Stance {
    kStanding,
    kBurrowed,
    kLeaf
};

__forceinline short Pose(const Suwako& p) {
    return p.attack_frame->unknown_a0[0];
}

__forceinline void StartLeafMove(Suwako& p, short action, bool jump) {
    p.rotation.z = 0;
    p.ResetInputHistory();
    if (jump) p.SetAction(action, 4);
    else p.SetAction(action);
}

__forceinline bool TryAirMovement(Suwako& p, short lock, unsigned jump) {
    if (p.TryAirGuardEscape()) return true;
    const int limit = 2 + (p.weather == Character::kExtraAirMove);
    if (p.TryAirDashForward(lock, jump, limit, 2)) return true;
    if (p.TryAirDashBack(lock, jump, limit, 2)) return true;
    if (p.input.buttons[3] >= 1 && (p.speed.y <= 0 || p.position.y > 100.0) &&
        p.spirit >= Character::kOrbCapacity && (lock <= p.ActionLock(Character::kFlight) || jump) &&
        CanCancelAction(p) && (p.input.horizontal || p.input.vertical)) {
        if (p.input.vertical > 0) {
            if (p.direction * p.input.horizontal > 0) p.SetAction(219);
            else if (p.direction * p.input.horizontal < 0) p.SetAction(219, 3);
            else p.SetAction(218);
            return true;
        }
        p.TurnKeepingSpeed();
        p.rotation.z = 0;
        if (p.direction * p.input.horizontal > 0) p.action_values[1] = 1;
        if (p.direction * p.input.horizontal < 0) p.action_values[1] = -1;
        if (p.direction * p.input.horizontal == 0) p.action_values[1] = 0;
        p.ResetInputHistory();
        p.SetAction(Character::kFlight);
        return true;
    }
    return false;
}

__forceinline bool CanStart(Suwako& p, short lock, int column, short id) {
    return lock <= p.ActionLock(id) ||
           (p.action >= 500 && p.action <= Character::kLastSkill && !p.skill_used[column]);
}

__forceinline void Start(Suwako& p, short lock, int column, short id) {
    RecordSkill(p, column);
    p.StartSkill(id, lock);
}

__forceinline bool TryGround623B(Suwako& p, short lock) {
    if (Pose(p) == kStanding) {
        Start(p, lock, 1, 520);
        return true;
    }
    if (Pose(p) == kBurrowed) {
        RecordSkill(p, 1);
        p.StartSkill(520, 6, lock);
        return true;
    }
    if (Pose(p) == kLeaf) {
        Start(p, lock, 1, 522);
        return true;
    }
    return false;
}

__forceinline bool TrySuwakoSpell(Suwako& p, short lock) {
    if (!CanPlaySpell(p, lock)) return false;
    switch (p.hand[0].id) {
    case 200:
        if (Pose(p) == kStanding) {
            p.StartSpell(600, lock);
            return true;
        }
        break;
    case 201:
        if (Pose(p) == kLeaf) {
            p.StartSpell(601, lock);
            return true;
        }
        break;
    case 202:
        if (Pose(p) == kStanding) {
            p.StartSpell(602, lock);
            return true;
        }
        if (Pose(p) == kBurrowed) {
            p.StartSpell(652, lock);
            return true;
        }
        break;
    case 203:
        if (Pose(p) == kLeaf) {
            p.StartSpell(603, lock);
            return true;
        }
        break;
    case 204:
        if (Pose(p) == kStanding) {
            p.StartSpell(604, lock);
            return true;
        }
        break;
    case 205:
        if (Pose(p) == kLeaf) {
            p.StartSpell(605, lock);
            return true;
        }
        if (Pose(p) == kBurrowed) {
            p.StartSpell(655, lock);
            return true;
        }
        break;
    case 206:
        if (Pose(p) == kLeaf) {
            p.StartSpell(656, lock);
            return true;
        }
        if (Pose(p) == kStanding) {
            p.StartSpell(606, lock);
            return true;
        }
        break;
    case 208:
        if (Pose(p) == kStanding) {
            p.StartSpell(608, lock);
            return true;
        }
        break;
    case 209:
        if (Pose(p) == kLeaf) {
            p.StartSpell(609, lock);
            return true;
        }
        break;
    case 210: p.StartSpell(610, lock); return true;
    case 211: p.StartSpell(611, lock); return true;
    case 212:
        if (Pose(p) == kBurrowed) {
            p.StartSpell(612, lock);
            return true;
        }
        break;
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

__forceinline bool TrySuwakoStrike(Suwako& p, short lock) {
    if (!AttackPressed(p, 0)) return false;
    if (p.IsGrounded()) {
        if (p.action == Character::kDashForward && p.sequence == 1 &&
            !p.input.vertical && Forward(p)) {
            if (lock <= p.ActionLock(305)) {
                Attack(p, 305);
                return true;
            }
        }
        if (CanCancelAction(p)) {
            if (Pose(p) == kLeaf) {
                if (Forward(p)) {
                    if (!p.input.vertical && lock <= p.ActionLock(332)) {
                        Attack(p, 332);
                        return true;
                    }
                    if (lock <= p.ActionLock(304)) {
                        Attack(p, 304);
                        return true;
                    }
                }
                if (lock <= p.ActionLock(303)) {
                    Attack(p, 303);
                    return true;
                }
            }
            if (Forward(p) && Pose(p) == kStanding) {
                if (Down(p) && lock <= p.ActionLock(331)) {
                    Attack(p, 331);
                    return true;
                }
                if (lock <= p.ActionLock(302)) {
                    Attack(p, 302);
                    return true;
                }
            }
        }
        if (CanCancelAction(p) && p.input.vertical >= 0 && Back(p) &&
            Pose(p) == kStanding && (lock <= p.ActionLock(330) || p.action == 330)) {
            Attack(p, 330);
            return true;
        }
        if (p.collision != Character::kNoContact && p.collision != Character::kParried &&
            Pose(p) == kStanding) {
            if (p.action == 320) {
                Attack(p, 321);
                return true;
            }
            if (p.action == 300) {
                Attack(p, 320);
                return true;
            }
        }
        if (fabs(p.position.x - p.opponent->position.x) > 90 &&
            Pose(p) == kStanding && lock <= p.ActionLock(301) && CanCancelAction(p)) {
            Attack(p, 301);
            return true;
        }
        if (lock <= p.ActionLock(300) && CanCancelAction(p) && Pose(p) == kStanding) {
            Attack(p, 300);
            return true;
        }
    } else if (CanCancelAction(p)) {
        if (Up(p) && !p.input.horizontal && lock <= p.ActionLock(309)) {
            Attack(p, 309);
            return true;
        }
        if (Down(p) && Forward(p) && lock <= p.ActionLock(308)) {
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
        if (p.collision != Character::kNoContact && p.collision != Character::kParried &&
            p.action == 321) {
            Attack(p, 322);
            return true;
        }
        if (lock <= p.ActionLock(306) && CanCancelAction(p)) {
            Attack(p, 306);
            return true;
        }
    }
    return false;
}

__forceinline bool TrySuwakoB(Suwako& p, short lock) {
    if (!AttackPressed(p, 1)) return false;
    if (p.IsGrounded()) {
        if (!CanCancelAction(p)) return false;
        if (p.action == Character::kDashForward && p.sequence == 1 &&
            !p.input.vertical && Forward(p)) {
            if (lock <= p.ActionLock(408)) {
                Attack(p, 408);
                return true;
            }
        }
        if (Forward(p) && Pose(p) == kLeaf && CanShoot(p, lock, 403)) {
            Attack(p, 403);
            return true;
        }
        if (CanShoot(p, lock, 402) && Pose(p) == kLeaf) {
            Attack(p, 402);
            return true;
        }
        if (Forward(p) && Pose(p) == kStanding && CanShoot(p, lock, 401)) {
            Attack(p, 401);
            return true;
        }
        if (CanShoot(p, lock, 400) && Pose(p) == kStanding) {
            Attack(p, 400);
            return true;
        }
    } else if (CanCancelAction(p)) {
        if (Down(p) && CanShoot(p, lock, 406)) {
            Attack(p, 406);
            return true;
        }
        if (Forward(p) && CanShoot(p, lock, 405)) {
            Attack(p, 405);
            return true;
        }
        if (CanShoot(p, lock, 404)) {
            Attack(p, 404);
            return true;
        }
    }
    return false;
}

__forceinline void ResolveSuwakoC(Suwako& p, short lock) {
    if (!AttackPressed(p, 2)) return;
    if (p.IsGrounded()) {
        if (!CanCancelAction(p)) return;
        if (p.action == Character::kDashForward && p.sequence == 1 &&
            !p.input.vertical && Forward(p)) {
            if (lock <= p.ActionLock(418)) {
                Attack(p, 418);
                return;
            }
        }
        // The forward and neutral leaf shots both use 412. A failed
        // first check can still reach the neutral lock check below.
        if (Pose(p) == kLeaf && Forward(p) && CanShoot(p, lock, 412)) {
            Attack(p, 412);
            return;
        }
        if (Pose(p) == kLeaf && CanShoot(p, lock, 412)) {
            Attack(p, 412);
            return;
        }
        if (Forward(p) && Pose(p) == kStanding && CanShoot(p, lock, 411)) {
            Attack(p, 411);
            return;
        }
        if (CanShoot(p, lock, 410) && CanCancelAction(p) && Pose(p) == kStanding)
            Attack(p, 410);
    } else {
        if (CanCancelAction(p)) {
            if (p.input.vertical <= 0 && Forward(p) && CanShoot(p, lock, 415)) {
                Attack(p, 415);
                return;
            }
            if (p.input.vertical > 0 && CanShoot(p, lock, 416)) {
                Attack(p, 416);
                return;
            }
        }
        if (CanShoot(p, lock, 414) && CanCancelAction(p)) Attack(p, 414);
    }
}

__forceinline bool TryGround214(Suwako& p, short lock) {
    if (p.skill_commands & k214C) {
        if (p.skill_levels[8] >= 1 && CanStart(p, lock, 0, 513) &&
            Pose(p) == kLeaf) {
            Start(p, lock, 0, 513);
            return true;
        }
        if (p.skill_levels[8] >= 1 && CanStart(p, lock, 0, 510) &&
            Pose(p) == kStanding) {
            Start(p, lock, 0, 511);
            return true;
        }
        if (p.skill_levels[4] >= 1 && CanStart(p, lock, 0, 506)) {
            if (Pose(p) == kStanding) {
                Start(p, lock, 0, 506);
                return true;
            }
            if (Pose(p) == kLeaf) {
                Start(p, lock, 0, 508);
                return true;
            }
        }
        if (DefaultSkill(p, 0) && CanStart(p, lock, 0, 501) && Pose(p) == kBurrowed) {
            Start(p, lock, 0, 501);
            return true;
        }
    }
    if (p.skill_commands & k214B) {
        if (p.skill_levels[8] >= 1 && CanStart(p, lock, 0, 510) &&
            Pose(p) == kLeaf) {
            Start(p, lock, 0, 512);
            return true;
        }
        if (p.skill_levels[8] >= 1 && CanStart(p, lock, 0, 510) &&
            Pose(p) == kStanding) {
            Start(p, lock, 0, 510);
            return true;
        }
        if (p.skill_levels[4] >= 1 && CanStart(p, lock, 0, 505)) {
            if (Pose(p) == kLeaf) {
                Start(p, lock, 0, 507);
                return true;
            }
            if (Pose(p) == kStanding) {
                Start(p, lock, 0, 505);
                return true;
            }
        }
        if (DefaultSkill(p, 0) && CanStart(p, lock, 0, 500) && Pose(p) == kBurrowed) {
            Start(p, lock, 0, 500);
            return true;
        }
    }
    return false;
}

__forceinline bool TryGround236(Suwako& p, short lock) {
    if (p.skill_commands & k236C) {
        if (p.skill_levels[10] >= 1 && CanStart(p, lock, 2, 550) &&
            Pose(p) == kBurrowed) {
            Start(p, lock, 2, 551);
            return true;
        }
        if (p.skill_levels[6] >= 1 && CanStart(p, lock, 2, 545) &&
            Pose(p) == kBurrowed) {
            Start(p, lock, 2, 546);
            return true;
        }
        if (((p.action >= 540 && p.action <= 544) || CanStart(p, lock, 2, 540)) &&
            Pose(p) == kBurrowed && p.action != 540 && p.action != 541) {
            Start(p, lock, 2, 541);
            return true;
        }
    }
    if (p.skill_commands & k236B) {
        if (p.skill_levels[10] >= 1 && CanStart(p, lock, 2, 550) &&
            Pose(p) == kBurrowed) {
            Start(p, lock, 2, 550);
            return true;
        }
        if (p.skill_levels[6] >= 1 && CanStart(p, lock, 2, 545) &&
            Pose(p) == kBurrowed) {
            Start(p, lock, 2, 545);
            return true;
        }
        if (((p.action >= 540 && p.action <= 544) || CanStart(p, lock, 2, 540)) &&
            Pose(p) == kBurrowed && p.action != 540 && p.action != 541) {
            Start(p, lock, 2, 540);
            return true;
        }
    }
    return false;
}

} // namespace

void Suwako::HandleInput() {
    const short lock = pattern->move_lock;
    const unsigned cancel = attack_frame->frame_flags & CharacterFrameData::kCanCancel;
    const unsigned jump = attack_frame->frame_flags & CharacterFrameData::kCanJumpCancel;

    if (TryCycleCard()) return;
    if ((cancel || jump) && skill_commands >= Character::kStoryIdle && skill_commands < 800) {
        SetAction(static_cast<short>(skill_commands));
        ResetInputHistory();
        return;
    }

    if (cancel || jump) {
        if (static_cast<bool>(OnGround() & !airborne)) {
            if (jump && lock >= 10 && Pose(*this) == kStanding && TryHighJump()) return;
            if (TryGuardEscape()) return;
            if (Pose(*this) == kStanding && TryJumpCancel(lock, jump)) return;

            // The high-lock fallback reads the live axes a second time.
            // The repeated tests are present in all three jumps.
            if (Pose(*this) == kLeaf) {
                if (((input.vertical < 0 && input.horizontal == 0) ||
                    (input.vertical < 0 && input.horizontal == 0 && lock >= 40)) &&
                    (lock <= ActionLock(Character::kJumpCancel) || jump) && CanCancelAction(*this)) {
                    StartLeafMove(*this, Character::kJumpCancel, true);
                    return;
                }
                if (((input.vertical < 0 && input.horizontal * direction > 0) ||
                    (input.vertical < 0 && input.horizontal * direction > 0 && lock >= 40)) &&
                    (lock <= ActionLock(Character::kJumpCancelForward) || jump) &&
                    CanCancelAction(*this)) {
                    StartLeafMove(*this, Character::kJumpCancelForward, true);
                    return;
                }
                if (((input.vertical < 0 && input.horizontal * direction < 0) ||
                    (input.vertical < 0 && input.horizontal * direction < 0 && lock >= 40)) &&
                    (lock <= ActionLock(Character::kJumpCancelBack) || jump) && CanCancelAction(*this)) {
                    StartLeafMove(*this, Character::kJumpCancelBack, true);
                    return;
                }
            }

            if (Pose(*this) == kLeaf) {
                if ((((movement_commands & Character::kDoubleRight) && direction == 1) ||
                    ((movement_commands & Character::kDoubleLeft) && direction == -1) ||
                    (input.buttons[3] > 0 && !input.vertical && input.horizontal * direction > 0)) &&
                    action != 206 && (lock <= ActionLock(206) || jump) && CanCancelAction(*this)) {
                    StartLeafMove(*this, 206, false);
                    return;
                }
                if ((((movement_commands & Character::kDoubleLeft) && direction == 1) ||
                    ((movement_commands & Character::kDoubleRight) && direction == -1) ||
                    (input.buttons[3] > 0 && !input.vertical && input.horizontal * direction < 0)) &&
                    action != 207 && (lock <= ActionLock(207) || jump) && CanCancelAction(*this)) {
                    StartLeafMove(*this, 207, false);
                    return;
                }
            }
            if (Pose(*this) == kStanding && TryDash(lock, jump)) return;
        } else if (TryAirMovement(*this, lock, jump)) {
            return;
        }
    }

    if (grayscale_time || !cancel) return;

    if (!timer_524) {
        if (IsGrounded()) {
            if (CardPressed(*this)) {
                // Down can roll the variant before ordinary card handling.
                if (input.vertical > 0 && lock <= ActionLock(690) &&
                    hand[0].id == 111 && CanCancelAction(*this)) {
                    bonus_condition = RandomRange(4) + 1;
                }
                if ((Pose(*this) == kStanding || Pose(*this) == kLeaf) && TrySystemCard(lock))
                return;
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 100:
                        if (Pose(*this) == kBurrowed) {
                            PlaySkill(*this, lock, 0, 500);
                            return;
                        }
                        break;
                    case 101:
                        if (Pose(*this) == kStanding) {
                            PlaySkill(*this, lock, 1, 520);
                            return;
                        }
                        if (Pose(*this) == kBurrowed) {
                            RecordSkill(*this, 1);
                            UseFourColumnSkill();
                            StartSkill(520, 6, lock);
                            return;
                        }
                        if (Pose(*this) == kLeaf) {
                            PlaySkill(*this, lock, 1, 522);
                            return;
                        }
                        break;
                    case 102:
                        if (Pose(*this) == kBurrowed && action != 540 && action != 541) {
                            PlaySkill(*this, lock, 2, 540);
                            return;
                        }
                        break;
                    case 103:
                        if (Pose(*this) == kStanding) {
                            PlaySkill(*this, lock, 3, 560);
                            return;
                        }
                        if (Pose(*this) == kLeaf) {
                            PlaySkill(*this, lock, 3, 562);
                            return;
                        }
                        break;
                    case 104:
                        if (Pose(*this) == kStanding) {
                            PlaySkill(*this, lock, 0, 505);
                            return;
                        }
                        if (Pose(*this) == kLeaf) {
                            PlaySkill(*this, lock, 0, 507);
                            return;
                        }
                        break;
                    case 105:
                        if (Pose(*this) == kLeaf) {
                            PlaySkill(*this, lock, 1, 525);
                            return;
                        }
                        break;
                    case 106:
                        if (Pose(*this) == kBurrowed) {
                            PlaySkill(*this, lock, 2, 545);
                            return;
                        }
                        break;
                    case 107:
                        if (Pose(*this) == kBurrowed) {
                            PlaySkill(*this, lock, 3, 567);
                            return;
                        }
                        if (Pose(*this) == kStanding) {
                            PlaySkill(*this, lock, 3, 565);
                            return;
                        }
                        break;
                    case 108:
                        if (Pose(*this) == kStanding) {
                            PlaySkill(*this, lock, 0, 510);
                            return;
                        }
                        if (Pose(*this) == kLeaf) {
                            PlaySkill(*this, lock, 0, 512);
                            return;
                        }
                        break;
                    case 110:
                        if (Pose(*this) == kBurrowed) {
                            PlaySkill(*this, lock, 2, 550);
                            return;
                        }
                        break;
                    case 111:
                        if (Pose(*this) == kStanding) {
                            Start(*this, lock, 3, 690);
                            bonus_condition = RandomRange(4) + 1;
                            return;
                        }
                        break;
                    }
                }
                if (TrySuwakoSpell(*this, lock)) return;
            }

            if (CanUseSkill()) {
                if (skill_commands & k623C) {
                    if (skill_levels[5] >= 1 && CanStart(*this, lock, 1, 526) &&
                        Pose(*this) == kLeaf) {
                        Start(*this, lock, 1, 526);
                        return;
                    }
                    // Ground 623C shares its lock with 623B. The burrowed
                    // route uses sequence 6 of action 522 instead of 520.
                    if (DefaultSkill(*this, 1) && CanStart(*this, lock, 1, 520)) {
                        if (Pose(*this) == kStanding) {
                            Start(*this, lock, 1, 520);
                            return;
                        }
                        if (Pose(*this) == kBurrowed) {
                            RecordSkill(*this, 1);
                            StartSkill(522, 6, lock);
                            return;
                        }
                        if (Pose(*this) == kLeaf) {
                            Start(*this, lock, 1, 522);
                            return;
                        }
                    }
                }
                if (skill_commands & k623B) {
                    if (skill_levels[5] >= 1 && CanStart(*this, lock, 1, 525) &&
                        Pose(*this) == kLeaf) {
                        Start(*this, lock, 1, 525);
                        return;
                    }
                    if (DefaultSkill(*this, 1) && CanStart(*this, lock, 1, 520) &&
                        TryGround623B(*this, lock)) return;
                }
                if (TryGround214(*this, lock)) return;
                if (TryGround236(*this, lock)) return;

                if (skill_commands & k2N2C) {
                    if (skill_levels[7] >= 1 && CanStart(*this, lock, 3, 566)) {
                        if (Pose(*this) == kBurrowed) {
                            Start(*this, lock, 3, 568);
                            return;
                        }
                        if (Pose(*this) == kStanding) {
                            Start(*this, lock, 3, 566);
                            return;
                        }
                    }
                    if (DefaultSkill(*this, 3) && CanStart(*this, lock, 3, 561)) {
                        if (Pose(*this) == kStanding) {
                            Start(*this, lock, 3, 561);
                            return;
                        }
                        if (Pose(*this) == kLeaf) {
                            Start(*this, lock, 3, 563);
                            return;
                        }
                    }
                }
                if (skill_commands & k2N2B) {
                    if (skill_levels[7] >= 1 && CanStart(*this, lock, 3, 565)) {
                        if (Pose(*this) == kBurrowed) {
                            Start(*this, lock, 3, 567);
                            return;
                        }
                        if (Pose(*this) == kStanding) {
                            Start(*this, lock, 3, 565);
                            return;
                        }
                    }
                    if (DefaultSkill(*this, 3) && CanStart(*this, lock, 3, 560)) {
                        if (Pose(*this) == kStanding) {
                            Start(*this, lock, 3, 560);
                            return;
                        }
                        if (Pose(*this) == kLeaf) {
                            Start(*this, lock, 3, 562);
                            return;
                        }
                    }
                }
            }
        } else {
            if (CardPressed(*this)) {
                if (CanPlaySkill(*this, lock)) {
                    switch (hand[0].id) {
                    case 100: PlaySkill(*this, lock, 0, 502); return;
                    case 102: PlaySkill(*this, lock, 2, 542); return;
                    case 105: PlaySkill(*this, lock, 1, 527); return;
                    case 106: PlaySkill(*this, lock, 2, 547); return;
                    case 109: PlaySkill(*this, lock, 1, 532); return;
                    case 110: PlaySkill(*this, lock, 2, 552); return;
                    }
                }
                if (CanPlaySpell(*this, lock)) {
                    switch (hand[0].id) {
                    case 201: StartSpell(651, lock); return;
                    case 203: StartSpell(653, lock); return;
                    case 204: StartSpell(654, lock); return;
                    case 207: StartSpell(657, lock); return;
                    case 209: StartSpell(659, lock); return;
                    }
                }
            }

            if (CanUseSkill()) {
                if (skill_commands & k623C) {
                    if (skill_levels[9] >= 1 && TrySkill(*this, lock, 1, 533)) return;
                    if (skill_levels[5] >= 1 && TrySkill(*this, lock, 1, 528)) return;
                }
                if (skill_commands & k623B) {
                    if (skill_levels[9] >= 1 && TrySkill(*this, lock, 1, 532)) return;
                    if (skill_levels[5] >= 1 && TrySkill(*this, lock, 1, 527)) return;
                }
                if (skill_commands & k236C) {
                    if (skill_levels[10] >= 1 && TrySkill(*this, lock, 2, 553)) return;
                    if (skill_levels[6] >= 1 && TrySkill(*this, lock, 2, 548)) return;
                    if (DefaultSkill(*this, 2) && TrySkill(*this, lock, 2, 543, 542)) return;
                }
                if (skill_commands & k236B) {
                    if (skill_levels[10] >= 1 && TrySkill(*this, lock, 2, 552)) return;
                    if (skill_levels[6] >= 1 && TrySkill(*this, lock, 2, 547)) return;
                    if (DefaultSkill(*this, 2) && TrySkill(*this, lock, 2, 542)) return;
                }
                if ((skill_commands & k214C) && DefaultSkill(*this, 0) &&
                    TrySkill(*this, lock, 0, 503)) return;
                if ((skill_commands & k214B) && DefaultSkill(*this, 0) &&
                    TrySkill(*this, lock, 0, 502, 500)) return;
            }
        }
    }

    if (TrySuwakoStrike(*this, lock)) return;
    if (TrySuwakoB(*this, lock)) return;
    ResolveSuwakoC(*this, lock);
}
