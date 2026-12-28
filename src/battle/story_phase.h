#pragma once

#include "battle/character.h"

// Story opponents keep the current phase at the front of the hand.
__forceinline const CardDefinition& CurrentPhase(Character& opponent) {
    const int id = opponent.hand[0].id;
    return *opponent.deck.Find(id);
}
