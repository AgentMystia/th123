#include "battle/battle_manager.h"
#include "battle/character.h"

namespace {

enum GuardAction {
    kGroundBreak = 143, kAirBreak = 145,
    kStandingBlock = Character::kFirstGuard, kCrouchingBlock = 154,
    kWrongStanding = 159, kWrongCrouching = 163
};

} // namespace

bool CBattleManagerBase::CheckGuard(AttackObject* attacker, Character* target) {
    switch (target->SelectGuard(attacker->snapshot.frame->attack_flags)) {
    case Character::kNoGuard:
        return false;
    case Character::kStandGuard:
        if (Guard(attacker, target))
            target->SetAction(kGroundBreak);
        else
            target->SetAction(kStandingBlock + attacker->snapshot.frame->hit_level);
        break;
    case Character::kCrouchGuard:
        if (Guard(attacker, target))
            target->SetAction(kGroundBreak);
        else
            target->SetAction(kCrouchingBlock + attacker->snapshot.frame->hit_level);
        break;
    case Character::kAirGuard:
        if (Guard(attacker, target))
            target->SetAction(kAirBreak);
        else
            target->SetAction(Character::kAirGuardAction);
        break;
    case Character::kWrongStandGuard:
        if (WrongGuard(attacker, target))
            target->SetAction(kGroundBreak);
        else
            target->SetAction(kWrongStanding + attacker->snapshot.frame->hit_level);
        break;
    case Character::kWrongCrouchGuard:
        if (WrongGuard(attacker, target))
            target->SetAction(kGroundBreak);
        else
            target->SetAction(kWrongCrouching + attacker->snapshot.frame->hit_level);
        break;
    case Character::kAutoGuard:
        if (Guard(attacker, target)) {
            if (target->IsGrounded())
                target->SetAction(kGroundBreak);
            else
                target->SetAction(kAirBreak);
        }
        return true;
    }
    target->Reset();
    return true;
}
