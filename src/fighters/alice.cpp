#include "fighters/alice.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Alice, AliceObject>;

Alice::Alice(PlayerInfo* player) : CharacterEx(player) {
    shadow_offset = -6.0f;
    objects = new CharacterObjectManager<Alice, AliceObject>(this);
}

void Alice::ResetRound() {
    for (int i = 0; i < 4; ++i) {
        doll_counts[i] = 0;
        doll_x[i] = 0.0f;
        doll_y[i] = 0.0f;
        advance_doll[i] = false;
    }
    wave_doll_count = 0;
    orbit_angle = 0;
    release_doll = false;
    CharacterEx::ResetRound();
}
