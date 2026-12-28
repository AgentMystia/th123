#include "fighters/alice.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Alice, AliceObject>;

Alice::Alice(PlayerInfo* player) : CharacterEx(player) {
    shadow_offset = -6.0f;
    objects = new CharacterObjectManager<Alice, AliceObject>(this);
}

void Alice::ResetRound() {
    for (int i = 0; i < 4; ++i) {
        unknown_890[i] = 0;
        unknown_89c[i] = 0.0f;
        unknown_8ac[i] = 0.0f;
        unknown_8bd[i] = false;
    }
    unknown_89a = 0;
    unknown_898 = 0;
    unknown_8bc = false;
    CharacterEx::ResetRound();
}
