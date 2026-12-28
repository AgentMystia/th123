#include "battle/battle_manager.h"
#include "battle/character.h"

typedef CharacterFrameData Frame;

// Each attack category has a corresponding defensive window on the current frame.
bool CBattleManagerBase::Parry(AttackObject* attacker, Character* target) {
    unsigned int flags = attacker->snapshot.frame->attack_flags;
    if (((flags & 0x2000) && (target->attack_frame->frame_flags & 0x8000)) ||
        ((flags & 0x4000) && (target->attack_frame->frame_flags & 0x10000)) ||
        ((flags & 0x8000) && (target->attack_frame->frame_flags & 0x20000)) ||
        ((flags & 0x10000) && (target->attack_frame->frame_flags & 0x40000))) {
        attacker->collision = AttackObject::kParried;
        target->collision = AttackObject::kParried;
        ResetOverlap();
        return true;
    }
    return false;
}

bool CBattleManagerBase::Graze(AttackObject* attacker, Character* target) {
    if (target->can_graze_strikes) {
        CreateContactEffect(201, target->direction);
        if (!(target->attack_frame->frame_flags & Frame::kGraze) && !target->graze_time)
            return false;
        if (attacker->snapshot.frame->attack_flags & Frame::kUngrazable)
            return false;
        if (attacker->snapshot.frame->attack_flags & Frame::kProjectile) {
            if (attacker->snapshot.frame->attack_flags & Frame::kGrazeCostsSpirit) {
                if (target->spirit < 10)
                    return false;
                target->SpendSpirit(10, 60);
            } else {
                if (target->spirit < 30)
                    return false;
                // Thirty spirit is the threshold. Only four are spent.
                target->SpendSpirit(4, 30);
            }
            attacker->collision = AttackObject::kGrazed;
            attacker->collision_limit = attacker->snapshot.collision_limit - 1;
        } else {
            if (target->spirit < 50)
                return false;
            target->SpendSpirit(50, 60);
        }
    } else {
        if (!(attacker->snapshot.frame->attack_flags & Frame::kProjectile))
            return false;
        if (attacker->snapshot.frame->attack_flags & Frame::kUngrazable)
            return false;
        if (!(target->attack_frame->frame_flags & Frame::kGraze) && !target->graze_time)
            return false;
        if (attacker->snapshot.frame->attack_flags & Frame::kGrazeCostsSpirit) {
            if (target->spirit < 4)
                return false;
            target->SpendSpirit(4, 30);
        }
        attacker->collision = AttackObject::kGrazed;
        attacker->collision_limit = attacker->snapshot.collision_limit - 1;
    }
    ++target->graze_count;
    CreateContactEffect(52, target->direction);
    ResetOverlap();
    return true;
}

bool CBattleManagerBase::CheckCharacter(AttackObject* attacker, Character* target) {
    unsigned int flags = attacker->snapshot.frame->attack_flags;
    if (flags & Frame::kProjectile) {
        if (!(flags & Frame::kIgnoreProjectileImmunity)) {
            if (target->projectile_immunity ||
                (target->attack_frame->frame_flags & Frame::kProjectileInvincible))
                return false;
        }
    } else {
        if (target->strike_immunity ||
            (target->attack_frame->frame_flags & Frame::kStrikeInvincible))
            return false;
    }
    int contact;
    if (flags & Frame::kThrow) {
        if (target->throw_immunity)
            return false;
        if (target->attack_frame->frame_flags & Frame::kNoThrow)
            return false;
        if (target->attack_frame->frame_flags & Frame::kThrowInvincible)
            return false;
        contact = OverlapPushbox(attacker, target);
    } else {
        contact = OverlapAttack(attacker, target);
    }
    if (!contact)
        return false;
    target->struck_by_melee = !(attacker->snapshot.frame->attack_flags & Frame::kProjectile);
    if (!Parry(attacker, target) && !Graze(attacker, target) && !CheckGuard(attacker, target))
        ApplyHit(attacker, target);
    return true;
}
