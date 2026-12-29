#include "fighters/aya.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Aya, AyaObject>;

Aya::Aya(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Aya, AyaObject>(this);
}

void Aya::ResetRound() {
    shadow_offset = -6.0f;
    stored_feathers = 0;
    speed_boost_time = 0;
    CharacterEx::ResetRound();
    crosswind_time = 0;
    skill_105_locked = 0;
}
