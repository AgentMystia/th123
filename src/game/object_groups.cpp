#include "battle/battle_manager.h"
#include "battle/character.h"

typedef CharacterFrameData Frame;

// Try the root first, then its children in creation order. Only the first
// successful contact is copied back to the other members of the group.
bool CBattleManagerBase::DamageGroup(AttackObject* attacker, AttackObject* target) {
    if (!(target->attack_frame->frame_flags & Frame::kDestructible))
        return false;
    if (!target->unknown_1ac)
        return false;
    if (attacker->children.empty())
        return DamageObject(attacker, target);
    if (DamageObject(attacker, target)) {
        attacker->CopyCollision(*attacker);
        return true;
    }
    for (Contacts::iterator it = attacker->children.begin(); it != attacker->children.end(); ++it) {
        if (DamageObject(*it, target)) {
            attacker->CopyCollision(**it);
            return true;
        }
    }
    return false;
}

bool CBattleManagerBase::ReflectGroup(AttackObject* attacker, AttackObject* target) {
    if ((target->attack_frame->attack_flags & Frame::kIgnoreReflection) || target->unknown_1a1)
        return false;
    if (!(target->snapshot.frame->attack_flags & Frame::kProjectile))
        return false;

    if (attacker->children.empty())
        return ReflectObject(attacker, target);
    if (ReflectObject(attacker, target))
        return true;
    for (Contacts::iterator it = attacker->children.begin(); it != attacker->children.end(); it++) {
        if (ReflectObject(*it, target))
            return true;
    }
    return false;
}

void CBattleManagerBase::HitCharacter(AttackObject* attacker, Character* target) {
    if (attacker->owner->knockout_snapshot || target->knockout_snapshot == 2)
        return;
    if (target->InAirHitstun() || target->limit >= 100)
        return;
    if (attacker->owner == target &&
        (attacker->snapshot.frame->attack_flags & Frame::kHitOwnSide) &&
        attacker->owner->opponent->knockout_snapshot)
        return;

    if (attacker->children.empty()) {
        CheckCharacter(attacker, target);
        return;
    }
    if (CheckCharacter(attacker, target)) {
        attacker->CopyCollision(*attacker);
        return;
    }
    for (Contacts::iterator it = attacker->children.begin(); it != attacker->children.end(); it++) {
        if (CheckCharacter(*it, target)) {
            attacker->CopyCollision(**it);
            return;
        }
    }
}
