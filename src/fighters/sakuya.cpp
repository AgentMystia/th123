#include "fighters/sakuya.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Sakuya, SakuyaObject>;

Sakuya::Sakuya(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Sakuya, SakuyaObject>(this);
}

void Sakuya::ResetRound() {
    CharacterEx::ResetRound();
    shadow_offset = -6.0f;
    unknown_892 = 0;
    unknown_890 = 0;
    unknown_894[3] = unknown_894[2] = unknown_894[1] = unknown_894[0] = 0;
    unknown_89c = false;
}
