#include "battle/battle_manager.h"
#include "battle/character.h"
#include "core/sound.h"

typedef CharacterFrameData Frame;

namespace {

// The guard meter and the visual hit reaction use the saved attack frame.
// HP changes to the attacker are deferred until both sides have been checked.
__forceinline void ApplyChip(CBattleManagerBase& battle, AttackObject* attacker,
                             Character* target) {
    if (!target->IsHit() && !target->limit_delay)
        battle.ResetCombo(attacker->controller, target);
    if (!target->knockout_snapshot) {
        short damage = attacker->ChipDamage();
        target->hp -= damage;
        if (target->hp < 1)
            target->hp = 1;
        if (attacker->controller->unknown_550[0] > 0)
            battle.hp_delta[attacker->controller->player_index] +=
                static_cast<short>(damage * attacker->controller->unknown_550[0]);
        if (target->controller->unknown_550[2] > 0)
            battle.hp_delta[attacker->controller->player_index] -=
                static_cast<short>(damage * target->controller->unknown_550[2]);
    }
}

__forceinline void ApplyBlock(AttackObject* attacker, Character* target, Frame* frame) {
    attacker->collision = AttackObject::kBlocked;
    attacker->collision_limit = attacker->snapshot.collision_limit - 1;
    attacker->hit_stop = frame->attacker_block_stop;
    target->hit_stop = frame->defender_block_stop;
    target->knockback.x = frame->knockback_x;
    target->knockback.y = frame->knockback_y;
}

__forceinline void GuardDelay(AttackObject* attacker, Character* target,
                              int weak, int medium, int strong) {
    if (!attacker->snapshot.frame->hit_level)
        target->recharge_delay = weak;
    if (attacker->snapshot.frame->hit_level == 1)
        target->recharge_delay = medium;
    if (attacker->snapshot.frame->hit_level >= 2)
        target->recharge_delay = strong;
}

} // namespace

void CBattleManagerBase::BreakGuard(AttackObject* attacker, Character* target) {
    Frame* frame = attacker->snapshot.frame;
    if (!attacker->owner->break_wrong_guard)
        target->BreakOrbs(1);
    ResetCombo(attacker->controller, target);
    attacker->collision = AttackObject::kBlocked;
    attacker->collision_limit = attacker->snapshot.collision_limit - 1;
    attacker->hit_stop = frame->attacker_block_stop;
    attacker->controller->combo_flags |= 4;
    target->hit_stop = frame->defender_block_stop;
    target->knockback.x = frame->knockback_x;
    target->knockback.y = frame->knockback_y;
    target->recovery_delay = 0x4000;
    attacker->controller->AddCardGauge(frame->block_card_gain);
    if (attacker->controller->unknown_550[1] > 0)
        card_delta[target->player_index] -=
            static_cast<short>((frame->block_card_gain / 2) * attacker->controller->unknown_550[1]);
    target->FaceOpponent();
    PlaySystemSound(20);
    CreateContactEffect(53, target->direction);
    ResetOverlap();
}

bool CBattleManagerBase::Guard(AttackObject* attacker, Character* target) {
    Frame* frame = attacker->snapshot.frame;
    ApplyChip(*this, attacker, target);
    if (frame->spirit_damage) {
        short before = target->spirit;
        if (attacker->snapshot.frame->attack_flags & Frame::kProjectile) {
            if (target->SelectGuard(attacker->snapshot.frame->attack_flags) ==
                Character::kAirGuard) {
                target->spirit -= frame->spirit_damage;
                GuardDelay(attacker, target, 60, 60, 75);
            } else {
                target->spirit -= frame->spirit_damage;
                GuardDelay(attacker, target, 60, 60, 60);
            }
        } else if (target->SelectGuard(attacker->snapshot.frame->attack_flags) ==
                Character::kAirGuard) {
            target->spirit -= attacker->snapshot.frame->spirit_damage / 2;
            GuardDelay(attacker, target, 60, 75, 90);
        }
        if (target->spirit <= 0 && target->spirit < before) {
            BreakGuard(attacker, target);
            return true;
        }
    }

    ApplyBlock(attacker, target, frame);
    target->unknown_49d = 1;
    short gain = static_cast<short>(frame->block_card_gain * attacker->controller->card_gain_scale);
    attacker->controller->AddCardGauge(gain);
    if (attacker->controller->unknown_550[1] > 0)
        card_delta[target->player_index] -=
            static_cast<short>((gain / 2) * attacker->controller->unknown_550[1]);
    target->FaceOpponent();
    PlaySystemSound(20);
    CreateContactEffect(50, target->direction);
    ResetOverlap();
    return false;
}

bool CBattleManagerBase::WrongGuard(AttackObject* attacker, Character* target) {
    Frame* frame = attacker->snapshot.frame;
    ApplyChip(*this, attacker, target);

    if ((attacker->snapshot.frame->attack_flags & Frame::kRequireDirection) ||
        attacker->owner->break_wrong_guard) {
        BreakGuard(attacker, target);
        return true;
    }
    if (frame->spirit_damage) {
        short before = target->spirit;
        if (attacker->snapshot.frame->attack_flags & Frame::kProjectile)
            target->spirit -= frame->spirit_damage * 2;
        else
            target->spirit -= frame->spirit_damage;
        GuardDelay(attacker, target, 60, 60, 90);
        if (target->spirit <= 0 && target->spirit < before) {
            BreakGuard(attacker, target);
            return true;
        }
    }

    ApplyBlock(attacker, target, frame);
    attacker->controller->AddCardGauge(static_cast<short>(frame->block_card_gain *
                                                          attacker->controller->card_gain_scale));
    if (attacker->controller->unknown_550[1] > 0)
        card_delta[target->player_index] -=
            static_cast<short>((frame->block_card_gain / 2) * attacker->controller->unknown_550[1]);
    target->FaceOpponent();
    PlaySystemSound(21);
    CreateContactEffect(51, target->direction);
    ResetOverlap();
    return false;
}
