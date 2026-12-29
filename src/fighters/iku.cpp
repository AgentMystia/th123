#include "fighters/iku.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Iku, IkuObject>;

Iku::Iku(PlayerInfo* player) : CharacterEx(player) {
    shadow_offset = -6.0f;
    objects = new CharacterObjectManager<Iku, IkuObject>(this);
}

void Iku::ResetRound() {
    background_y = 0.0f;
    entrance_tint = counter_time = evasion_time = 0;
    unknown_890[2] = unknown_890[1] = unknown_890[0] = 0;
    CharacterEx::ResetRound();
}
