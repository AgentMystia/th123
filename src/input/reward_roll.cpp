#include "input/progress.h"
#include "core/random.h"

bool GameProgress::RollReward(char rarity) {
    // Even unused bonus slots consume one draw.
    int roll = RandomRange(100);
    switch (rarity) {
    case 1: return roll < 33;
    case 2: return roll < 20;
    case 3: return roll < 16;
    case 4: return roll < 13;
    case 5: return roll < 10;
    default: return false;
    }
}
