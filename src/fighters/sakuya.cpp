#include "fighters/sakuya.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Sakuya, SakuyaObject>;

Sakuya::Sakuya(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Sakuya, SakuyaObject>(this);
}

void Sakuya::ResetRound() {
    CharacterEx::ResetRound();
    shadow_offset = -6.0f;
    slow_time = 0;
    freeze_time = 0;
    orbit_count = rate_bonus_time = unknown_896 = opponent_freeze_time = 0;
    release_orbit = false;
}
