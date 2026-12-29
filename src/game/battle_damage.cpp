#include "battle/battle_manager.h"
#include "game/battle_health.h"

// Direct damage bypasses the box and guard checks.
void CBattleManagerBase::ApplyDamage(AttackObject* attacker, Character* target, int base_damage,
                                     int rate, short hits, bool scale) {
    if (!target->IsHit() && !target->limit_delay)
        ResetCombo(attacker->controller, target);

    int damage = base_damage;
    if (scale)
        damage = static_cast<int>(base_damage * attacker->DamageScale());
    if (attacker->controller->card_drain == 0)
        target->AddCardGauge(damage / 20);
    attacker->controller->combo_hits += hits;
    attacker->controller->combo_rate *= rate / 1000.0;
    attacker->controller->combo_damage += damage;

    short change = 0;
    if (attacker->controller->life_drain > 0)
        change = static_cast<short>(damage * attacker->controller->life_drain);
    // The second check reads the target's multiplier but still uses the
    // attacker's multiplier. It replaces the result instead of adding it.
    if (target->controller->damage_reflection > 0)
        change = static_cast<short>(damage * attacker->controller->life_drain);
    attacker->controller->hp = AdjustedHp(attacker->controller, change);
    target->hp -= damage;
    if (target->hp <= 0) {
        target->hp = 0;
        KnockOut(target);
    }
    target->accumulated_damage += static_cast<int>(damage * target->damage_accumulation_scale);
}
