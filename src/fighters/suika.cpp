#include "fighters/suika.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Suika, SuikaObject>;

Suika::Suika(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Suika, SuikaObject>(this);
}

void Suika::ResetRound() {
    shadow_offset = -6.0f;
    CharacterEx::ResetRound();
    spirit_drain_time = 0;
    giant_time = 0;
    mist_active = false;
}
