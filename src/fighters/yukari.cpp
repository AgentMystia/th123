#include "fighters/yukari.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Yukari, YukariObject>;

Yukari::Yukari(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Yukari, YukariObject>(this);
}

void Yukari::ResetRound() {
    CharacterEx::ResetRound();
    shadow_offset = -6.0f;
    for (int i = 0; i < 2; ++i) {
        unknown_898[i] = 0.0f;
        unknown_8a0[i] = 0.0f;
    }
    unknown_8a8[2] = unknown_8a8[1] = unknown_8a8[0] = 0;
    unknown_8b2 = 0;
    unknown_8ae = 0;
    unknown_8b0 = 0;
    unknown_8d0 = 0;
    unknown_890 = 0;
    unknown_892 = 0;
    unknown_894 = false;
    unknown_895 = false;
    unknown_8b4 = 0;
    for (int i = 0; i < 3; ++i) {
        unknown_8b8[i] = 0.0f;
        unknown_8c4[i] = 0.0f;
    }
}
