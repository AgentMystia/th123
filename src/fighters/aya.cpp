#include "fighters/aya.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Aya, AyaObject>;

Aya::Aya(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Aya, AyaObject>(this);
}

void Aya::ResetRound() {
    shadow_offset = -6.0f;
    unknown_890 = 0;
    unknown_892 = 0;
    CharacterEx::ResetRound();
    unknown_894 = 0;
    unknown_896 = false;
}
