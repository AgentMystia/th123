#include "fighters/suwako.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Suwako, SuwakoObject>;

Suwako::Suwako(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Suwako, SuwakoObject>(this);
}

void Suwako::ResetRound() {
    shadow_offset = -6.0f;
    CharacterEx::ResetRound();
    unknown_890 = false;
    release_orbiting_shots = false;
    curse_type = 0;
    bonus_condition = 0;
    bonus_orbs_active = false;
    bonus_orbs_fast = false;
    curse_time = 0;
    attack_bonus_time = 0;

    float args[3] = { 0.0f, 0.0f, 4.0f };
    Spawn(990, position.x, position.y, direction, -1, args, 3);
}
