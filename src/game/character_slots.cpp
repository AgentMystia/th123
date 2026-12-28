#include "game/character_manager.h"

Character* CharacterManager::Get(unsigned int slot) const {
    return slots[slot];
}

bool CharacterManager::IsActive(unsigned int slot) const {
    return active[slot];
}

void CharacterManager::Swap(unsigned int first, unsigned int second) {
    Character* previous = slots[first];
    slots[first] = slots[second];
    slots[second] = previous;

    bool was_active = active[first];
    active[first] = active[second];
    active[second] = was_active;
}

bool CharacterManager::Activate(unsigned int slot) {
    if (!active[slot]) {
        if (slots[slot]) {
            active[slot] = true;
            RebuildRoster();
        } else {
            return false;
        }
    }
    return true;
}

void CharacterManager::Reset() {
    for (int i = 0; i < kSlots; ++i) {
        active[i] = false;
        if (slots[i]) {
            retired.push_back(slots[i]);
            slots[i] = 0;
        }
    }
    roster.clear();
    SetEvent(release_event);
}

void CharacterManager::RebuildRoster() {
    roster.clear();
    for (int i = 0; i < kSlots; ++i) {
        if (slots[i] && active[i]) {
            roster.push_back(slots[i]);
        }
    }
}
