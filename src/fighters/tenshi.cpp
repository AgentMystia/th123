#include "fighters/tenshi.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Tenshi, TenshiObject>;

Tenshi::Tenshi(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Tenshi, TenshiObject>(this);
}

void Tenshi::ResetRound() {
    CharacterEx::ResetRound();
    shadow_offset = -6.0f;
    for (int i = 0; i < 8; ++i)
        unknown_890[i] = 0.0f;
    for (int i = 0; i < 12; ++i) {
        unknown_8b0[i] = 0.0f;
        unknown_8e0[i] = 0.0f;
    }
    unknown_910 = 0.0f;
    unknown_914 = 0.0f;
    unknown_918 = false;
    unknown_92c = false;
    unknown_92e = 0;
    unknown_91a = 0;
    unknown_91c = 0;
    for (int i = 0; i < 3; ++i)
        unknown_920[i] = 0;
}
