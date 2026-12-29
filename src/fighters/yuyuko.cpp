#include "fighters/yuyuko.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Yuyuko, YuyukoObject>;

Yuyuko::Yuyuko(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Yuyuko, YuyukoObject>(this);
}

void Yuyuko::ResetRound() {
    shadow_offset = -6.0f;
    for (int i = 0; i < kStateCount; ++i)
        state[i] = 0;
    CharacterEx::ResetRound();
}
