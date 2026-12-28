#include "fighters/patchouli.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Patchouli, PatchouliObject>;

Patchouli::Patchouli(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Patchouli, PatchouliObject>(this);
}

void Patchouli::ResetRound() {
    shadow_offset = -6.0f;
    unknown_890 = 0;
    unknown_892 = 0;
    unknown_8a4 = 0.0f;
    unknown_894[3] = unknown_894[2] = unknown_894[1] = unknown_894[0] = 0;
    unknown_894[7] = unknown_894[6] = unknown_894[5] = unknown_894[4] = 0;
    CharacterEx::ResetRound();

    // Patchouli has a fifth starting skill.
    base_skill_levels[4] = 0;
}
