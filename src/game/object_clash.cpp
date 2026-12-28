#include "battle/battle_manager.h"
#include "battle/attack_object.h"

// A nonzero move lock takes priority over the action lock. A tie between
// two moves consumes both shots differently from a tie between two actions.
bool CBattleManagerBase::Clash(AttackObject* first, AttackObject* second) {
    if (!OverlapHurtboxes(first, second))
        return false;

    if (first->snapshot.pattern->move_lock) {
        if (first->snapshot.pattern->move_lock == second->snapshot.pattern->move_lock) {
            first->RegisterCollision(AttackObject::kClashLost);
            second->RegisterCollision(AttackObject::kClashLost);
        } else if (first->snapshot.pattern->move_lock < second->snapshot.pattern->move_lock) {
            first->RegisterCollision(AttackObject::kClashLost);
            second->RegisterCollision(AttackObject::kClashWon);
        } else if (second->snapshot.pattern->move_lock) {
            first->RegisterCollision(AttackObject::kClashWon);
            second->RegisterCollision(AttackObject::kClashLost);
        } else if (first->snapshot.pattern->move_lock < second->snapshot.pattern->action_lock) {
            first->RegisterCollision(AttackObject::kClashLost);
        } else {
            first->RegisterCollision(AttackObject::kClashWon);
            second->RegisterCollision(AttackObject::kClashCanceled);
        }
    } else if (second->snapshot.pattern->move_lock) {
        if (second->snapshot.pattern->action_lock < 0) {
            second->RegisterCollision(AttackObject::kClashLost);
        } else {
            first->RegisterCollision(AttackObject::kClashCanceled);
            second->RegisterCollision(AttackObject::kClashWon);
        }
    } else if (first->snapshot.pattern->action_lock > second->snapshot.pattern->action_lock) {
        second->RegisterCollision(AttackObject::kClashLost);
    } else if (first->snapshot.pattern->action_lock < second->snapshot.pattern->action_lock) {
        first->RegisterCollision(AttackObject::kClashLost);
    } else {
        first->RegisterCollision(AttackObject::kClashWon);
        second->RegisterCollision(AttackObject::kClashWon);
    }
    ResetOverlap();
    return true;
}
