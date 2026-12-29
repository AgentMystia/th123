#include "fighters/reimu.h"

#include "fighters/object_pool_impl.h"

// The same layout is used by each specialization.
typedef CharacterObjectManager<Reimu, ReimuObject> ReimuObjectManager;
TH123_SIZE(ReimuObjectManager, 0x68);
TH123_OFFSET(ReimuObjectManager, owner, 0x64);

template class CharacterObjectManager<Reimu, ReimuObject>;

Reimu::Reimu(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Reimu, ReimuObject>(this);
}

void Reimu::ResetRound() {
    shadow_offset = -6.0f;
    entrance_effect_spawned = 0;
    unknown_894[3] = unknown_894[2] = unknown_894[1] = unknown_894[0] = 0.0f;
    unknown_894[7] = unknown_894[6] = unknown_894[5] = unknown_894[4] = 0.0f;
    skill_106_active = false;
    unknown_8b4[2] = unknown_8b4[1] = unknown_8b4[0] = 0;
    CharacterEx::ResetRound();
}
