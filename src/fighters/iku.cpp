#include "fighters/iku.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Iku, IkuObject>;

Iku::Iku(PlayerInfo* player) : CharacterEx(player) {
    shadow_offset = -6.0f;
    objects = new CharacterObjectManager<Iku, IkuObject>(this);
}

void Iku::ResetRound() {
    unknown_8a4 = 0.0f;
    unknown_89c[2] = unknown_89c[1] = unknown_89c[0] = 0;
    unknown_890[2] = unknown_890[1] = unknown_890[0] = 0;
    CharacterEx::ResetRound();
}
