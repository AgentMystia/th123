#include "fighters/chirno.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Chirno, ChirnoObject>;

Chirno::Chirno(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Chirno, ChirnoObject>(this);
}

void Chirno::ResetRound() {
    shadow_offset = -6.0f;
    effect_timer = 0;
    CharacterEx::ResetRound();
}
