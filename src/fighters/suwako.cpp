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
    unknown_891 = false;
    unknown_894 = 0;
    unknown_898 = 0;
    unknown_89c = false;
    unknown_89d = false;
    unknown_8a0 = 0;
    unknown_8a4 = 0;

    float args[3] = { 0.0f, 0.0f, 4.0f };
    Spawn(990, position.x, position.y, direction, -1, args, 3);
}
