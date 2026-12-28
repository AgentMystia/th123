#pragma once

#include "battle/character.h"

// Only the low signed word of an HP adjustment is applied. The adjustment
// itself cannot knock out a player, even when both sides land a hit.
static __forceinline short AdjustedHp(const Character* player, short change) {
    return max(min(player->hp + change, player->max_hp), 1);
}
