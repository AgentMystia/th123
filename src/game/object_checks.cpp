#include "battle/battle_manager.h"
#include "battle/character.h"
#include "core/sound.h"

typedef CharacterFrameData Frame;

bool CBattleManagerBase::DamageObject(AttackObject* attacker, AttackObject* target) {
    if (!OverlapAttack(attacker, target))
        return false;

    attacker->collision_limit = attacker->snapshot.collision_limit - 1;
    attacker->collision = AttackObject::kObjectHit;
    attacker->hit_stop = attacker->snapshot.frame->attacker_hit_stop;
    target->hp -= attacker->snapshot.frame->damage;
    PlaySystemSound(attacker->snapshot.frame->hit_sound);
    CreateContactEffect(attacker->snapshot.frame->hit_effect, attacker->direction);
    ResetOverlap();
    return true;
}

bool CBattleManagerBase::ReflectObject(AttackObject* attacker, AttackObject* target) {
    if (target->controller == attacker->controller)
        return true;
    if (!(attacker->snapshot.frame->frame_flags & Frame::kReflector))
        return false;
    if (!OverlapHurtboxes(attacker, target))
        return false;
    target->Reflect(*attacker);
    ++attacker->reflections;
    ResetOverlap();
    return true;
}
