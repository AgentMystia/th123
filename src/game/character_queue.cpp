#include "game/character_manager.h"

// VC8 emits both list insertions as out-of-line calls in this pair.
#pragma inline_depth(0)
void CharacterManager::Load(unsigned int slot, PlayerInfo* player, bool async) {
    if (slot > kSlots - 1) {
        return;
    }
    Release(slot);
    if (async) {
        Request request = {slot, player};
        pending.push_back(request);
        SetEvent(load_event);
    } else {
        Create(slot, player);
    }
}

void CharacterManager::Release(unsigned int slot) {
    if (slot <= kSlots - 1 && slots[slot]) {
        active[slot] = false;
        RebuildRoster();
        retired.push_back(slots[slot]);
        slots[slot] = 0;
        SetEvent(release_event);
    }
}

#pragma inline_depth()
