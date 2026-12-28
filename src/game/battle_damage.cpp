#include "battle/battle_manager.h"
#include "battle/character.h"

static __forceinline short AdjustedHp(const Character* player, short change) {
    return max(min(player->hp + change, player->max_hp), 1);
}

// Direct damage bypasses the box and guard checks.
void CBattleManagerBase::ApplyDamage(AttackObject* attacker, Character* target, int base_damage,
                                     int rate, short hits, bool scale) {
    if (!target->IsHit() && !target->limit_delay)
        ResetCombo(attacker->controller, target);

    int damage = base_damage;
    if (scale)
        damage = static_cast<int>(base_damage * attacker->DamageScale());
    if (attacker->controller->unknown_550[1] == 0)
        target->AddCardGauge(damage / 20);
    attacker->controller->combo_hits += hits;
    attacker->controller->combo_rate *= rate / 1000.0;
    attacker->controller->combo_damage += damage;

    short change = 0;
    if (attacker->controller->unknown_550[0] > 0)
        change = static_cast<short>(damage * attacker->controller->unknown_550[0]);
    // The second check reads the target's multiplier but still uses the
    // attacker's multiplier. It replaces the result instead of adding it.
    if (target->controller->unknown_550[2] > 0)
        change = static_cast<short>(damage * attacker->controller->unknown_550[0]);
    attacker->controller->hp = AdjustedHp(attacker->controller, change);
    target->hp -= damage;
    if (target->hp <= 0) {
        target->hp = 0;
        KnockOut(target);
    }
    target->unknown_188 += static_cast<int>(damage * target->unknown_55c);
}
