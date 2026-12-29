#include "fighters/komachi.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Komachi, KomachiObject>;

Komachi::Komachi(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Komachi, KomachiObject>(this);
}

void Komachi::ResetRound() {
    CharacterEx::ResetRound();
    shadow_offset = -6.0f;
    unknown_890 = 0;
    spirit_trigger_time = 0;
}
