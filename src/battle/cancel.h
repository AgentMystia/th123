#pragma once

#include "battle/character.h"

// For actions above 299, collision states 0 and 3 block the transition.
static __forceinline bool CanCancelAction(const CharacterEx& player) {
    return (player.action > Character::kLastNormal &&
            player.collision != 0 && player.collision != 3) ||
           player.action < Character::kFirstSkill;
}
