#pragma once

#include "fighters/input_actions.h"

namespace fighter_input {

// These fighters test the target lock before the spirit threshold for B,
// and also test the action lock of both dash shots.
static __forceinline bool CanShootB(CharacterEx& p, short lock, short id) {
    return lock <= p.ActionLock(id) && p.spirit >= Character::kOrbCapacity;
}

static __forceinline void ResolveLockedShots(CharacterEx& p, short lock, unsigned options) {
    if (AttackPressed(p, 1)) {
        if (p.IsGrounded()) {
            if (p.action == Character::kDashForward && !p.input.vertical && Forward(p) &&
                lock <= p.ActionLock(408)) {
                Attack(p, 408);
                return;
            }
            if (CanCancelAction(p)) {
                if (Down(p) && Forward(p) && CanShootB(p, lock, 402)) {
                    Attack(p, 402);
                    return;
                }
                if (Down(p) && CanShootB(p, lock, 402)) {
                    Attack(p, 402);
                    return;
                }
                const short forward = (options & kForwardB) ? 401 : 400;
                if (!p.input.vertical && Forward(p) && CanShootB(p, lock, forward)) {
                    Attack(p, forward);
                    return;
                }
                if (CanShootB(p, lock, 400) && CanCancelAction(p)) {
                    Attack(p, 400);
                    return;
                }
            }
        } else if (CanCancelAction(p)) {
            if (Down(p) && CanShootB(p, lock, 406)) {
                Attack(p, 406);
                return;
            }
            if (!(options & kForwardB) && !p.input.vertical && Forward(p) &&
                CanShootB(p, lock, 404)) {
                Attack(p, 404);
                return;
            }
            if (CanShootB(p, lock, 404) && CanCancelAction(p)) {
                Attack(p, 404);
                return;
            }
        }
    }

    if (AttackPressed(p, 2)) {
        if (p.IsGrounded()) {
            if (p.action == Character::kDashForward && !p.input.vertical && Forward(p) &&
                lock <= p.ActionLock(418)) {
                Attack(p, 418);
                return;
            }
            if (p.spirit >= Character::kOrbCapacity && CanCancelAction(p)) {
                if (Down(p) && Forward(p) && lock <= p.ActionLock(412)) {
                    Attack(p, 412);
                    return;
                }
                if (Down(p) && lock <= p.ActionLock(412)) {
                    Attack(p, 412);
                    return;
                }
                const short forward = (options & kForwardC) ? 411 : 410;
                if (!p.input.vertical && Forward(p) && lock <= p.ActionLock(forward)) {
                    Attack(p, forward);
                    return;
                }
                if (lock <= p.ActionLock(410) && CanCancelAction(p)) {
                    Attack(p, 410);
                    return;
                }
            }
        } else if (p.spirit >= Character::kOrbCapacity && CanCancelAction(p)) {
            if (Down(p) && lock <= p.ActionLock(416)) {
                Attack(p, 416);
                return;
            }
            if ((options & kForwardC) && !p.input.vertical && Forward(p) &&
                lock <= p.ActionLock(415)) {
                Attack(p, 415);
                return;
            }
            if (lock <= p.ActionLock(414) && CanCancelAction(p)) {
                Attack(p, 414);
                return;
            }
        }
    }
}

} // namespace fighter_input
