#include "fighters/patchouli.h"

#include "fighters/object_pool_impl.h"

template class CharacterObjectManager<Patchouli, PatchouliObject>;

Patchouli::Patchouli(PlayerInfo* player) : CharacterEx(player) {
    objects = new CharacterObjectManager<Patchouli, PatchouliObject>(this);
}

void Patchouli::ResetRound() {
    shadow_offset = -6.0f;
    spell_605_time = 0;
    unknown_892 = 0;
    push_strength = 0.0f;
    unknown_894[3] = unknown_894[2] = unknown_894[1] = unknown_894[0] = 0;
    spell_606_time = armor_time = bubble_count = shard_redirect_time = 0;
    CharacterEx::ResetRound();

    // Patchouli has a fifth starting skill.
    base_skill_levels[4] = 0;
}
