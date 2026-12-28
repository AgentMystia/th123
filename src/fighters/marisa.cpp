#include "fighters/marisa.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Marisa, MarisaObject>;

Marisa::Marisa(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Marisa, MarisaObject>(this);
}

void Marisa::ResetRound() {
    unknown_898[3] = unknown_898[2] = unknown_898[1] = unknown_898[0] = 0.0f;
    unknown_890[2] = unknown_890[1] = unknown_890[0] = 0;
    unknown_8a8 = false;
    shadow_offset = -6.0f;
    CharacterEx::ResetRound();
}
