#include "battle/character.h"
#include "battle/info_manager.h"

void Character::BreakOrbs(char count) {
    for (int i = 0; i < count; ++i) {
        if (max_spirit <= 0) {
            return;
        }
        max_spirit -= kOrbCapacity;
        if (max_spirit < 0) {
            max_spirit = 0;
        }
        spirit = max_spirit;
        recharge_delay = 0;
        g_InfoManager->CreateSpiritEffect(CInfoManagerBase::kBreakOrb, player_index,
                                          max_spirit / kOrbCapacity);
    }
}

namespace {

// Each tier adds one more periodic increment to all those of the preceding tier.
__forceinline void AddSpiritBonus(Character& object, int tier) {
    if (g_BattleFrame % 2 == 0) {
        ++object.spirit;
    }
    if (tier >= 2 && g_BattleFrame % 4 == 0) {
        ++object.spirit;
    }
    if (tier >= 3 && g_BattleFrame % 6 == 0) {
        ++object.spirit;
    }
    if (tier >= 4 && g_BattleFrame % 6 == 3) {
        ++object.spirit;
    }
}

} // namespace

void Character::UpdateSpirit() {
    if (time_stop) {
        return;
    }

    // Rebuilding capacity proceeds even while ordinary recharging is delayed.
    if (max_spirit < kFullSpirit && rebuild_progress < kRepairTime) {
        if (weather == kFastRepair) {
            rebuild_progress += 50;
        } else {
            if (max_spirit <= 4 * kOrbCapacity) {
                rebuild_progress += 5;
            }
            if (max_spirit <= 3 * kOrbCapacity) {
                rebuild_progress += 2;
            }
            if (max_spirit <= 2 * kOrbCapacity) {
                rebuild_progress += 3;
            }
            if (max_spirit <= kOrbCapacity) {
                rebuild_progress += 8;
            }
            if (max_spirit <= 0) {
                rebuild_progress += 10;
            }
        }
        if (rebuild_progress >= kRepairTime) {
            g_InfoManager->CreateSpiritEffect(CInfoManagerBase::kRestoreOrb, player_index,
                                              max_spirit / kOrbCapacity);
            max_spirit += kOrbCapacity;
            rebuild_progress = 0;
        }
    }

    if (recharge_delay) {
        --recharge_delay;
        return;
    }
    if (weather == kFastRecharge) {
        spirit += 12;
    } else {
        spirit += 6;
    }

    if (spirit_bonus >= 1) {
        AddSpiritBonus(*this, 1);
    }
    if (spirit_bonus >= 2) {
        AddSpiritBonus(*this, 2);
    }
    if (spirit_bonus >= 3) {
        AddSpiritBonus(*this, 3);
    }
    if (spirit_bonus >= 4) {
        AddSpiritBonus(*this, 4);
    }
    if (max_spirit < spirit) {
        spirit = max_spirit;
    }
}
