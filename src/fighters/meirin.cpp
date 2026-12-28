#include "fighters/meirin.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Meirin, MeirinObject>;

Meirin::Meirin(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Meirin, MeirinObject>(this);
}

void Meirin::ResetRound() {
    shadow_offset = -6.0f;
    effect_timer = 0;
    CharacterEx::ResetRound();
}
