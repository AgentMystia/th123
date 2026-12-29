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
    scatter_delay = scatter_timer = skill_106_count = 0;
    edge_step = 0;
    target_timer = 0;
    edge_timer = 0;
    ring_tick = 0;
    unknown_890 = 0;
    unknown_892 = 0;
    unknown_894 = false;
    unknown_895 = false;
    skill_111_count = 0;
    for (int i = 0; i < 3; ++i) {
        unknown_8b8[i] = 0.0f;
        unknown_8c4[i] = 0.0f;
    }
}
