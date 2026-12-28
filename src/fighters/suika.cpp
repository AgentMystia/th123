#include "fighters/suika.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Suika, SuikaObject>;

Suika::Suika(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Suika, SuikaObject>(this);
}

void Suika::ResetRound() {
    shadow_offset = -6.0f;
    CharacterEx::ResetRound();
    unknown_890 = 0;
    unknown_892 = 0;
    unknown_894 = false;
}
