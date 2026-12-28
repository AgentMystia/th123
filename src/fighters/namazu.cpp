#include "fighters/namazu.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Namazu, NamazuObject>;

Namazu::Namazu(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Namazu, NamazuObject>(this);
}

void Namazu::ResetRound() {
    shadow_offset = -6.0f;
    for (int i = 0; i < 4; ++i)
        unknown_890[i] = 0;
    CharacterEx::ResetRound();
}
