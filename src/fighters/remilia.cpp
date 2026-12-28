#include "fighters/remilia.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Remilia, RemiliaObject>;

Remilia::Remilia(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Remilia, RemiliaObject>(this);
}

void Remilia::ResetRound() {
    shadow_offset = -6.0f;
    effect_timer = 0;
    CharacterEx::ResetRound();
}
