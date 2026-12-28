#include "input/progress.h"
#include "battle/cards.h"
#include "core/random.h"

bool GameProgress::QueueRandomReward() {
    int roll = RandomRange(100);
    char rarity;
    if (roll >= 50) {
        rarity = 1;
    } else if (roll >= 20) {
        rarity = 2;
    } else if (roll >= 6) {
        rarity = 3;
    } else if (roll >= 2) {
        rarity = 4;
    } else {
        rarity = 5;
    }

    std::deque<unsigned> candidates;
    CardCatalog catalog;
    // Keep the system cards first, then walk the unlocked roster in menu order.
    CardMap::iterator it;
    for (it = g_SystemCards.begin(); it != g_SystemCards.end(); ++it) {
        if (it->second.rarity == rarity) {
            candidates.push_back((kSystemCards << 16) | it->first);
        }
    }
    for (unsigned i = 0; i < GetGameProgress()->characters.size(); ++i) {
        int character = GetGameProgress()->characters[i];
        catalog.LoadAll(character, false, false);
        for (it = catalog.definitions.begin(); it != catalog.definitions.end(); ++it) {
            if (it->second.rarity == rarity) {
                candidates.push_back((character << 16) | it->first);
            }
        }
        catalog.Clear();
    }
    if (candidates.empty()) {
        return false;
    }
    rewards.insert(candidates[RandomRange(candidates.size())]);
    return true;
}

bool GameProgress::QueueSystemReward(int character) {
    CardCatalog catalog;
    for (CardMap::iterator it = g_SystemCards.begin(); it != g_SystemCards.end(); ++it) {
        if (it->second.reward_character == character) {
            rewards.insert((kSystemCards << 16) | it->first);
            return true;
        }
    }
    return false;
}

bool GameProgress::QueueDeckRewards(int character, const CardDeck& deck) {
    CardCatalog catalog;
    catalog.LoadAll(character, false, false);
    for (CardDeck::const_iterator it = deck.begin(); it != deck.end(); ++it) {
        CardMap::iterator found = catalog.definitions.find(*it);
        if (found == catalog.definitions.end()) {
            continue;
        }
        if (RandomU32() & 1) {
            rewards.insert((character << 16) | *it);
        }
        // Stop after awarding the first missing bonus from this card.
        for (int i = 0; i < 3; ++i) {
            if (RollReward(found->second.reward_rarity[i])) {
                CardCounts::iterator owned =
                    character_cards[character].find(found->second.rewards[i]);
                if (owned != character_cards[character].end() && owned->second == 0) {
                    rewards.insert((character << 16) | found->second.rewards[i]);
                    break;
                }
            }
        }
    }
    catalog.Clear();
    return true;
}

bool GameProgress::QueueWeightedRewards(int character, const CardDeck& deck) {
    // This path still loads the catalog even though it only looks up copy counts.
    CardCatalog catalog;
    catalog.LoadAll(character, false, false);
    for (CardDeck::const_iterator it = deck.begin(); it != deck.end(); ++it) {
        CardCounts::iterator owned = character_cards[character].find(*it);
        if (owned != character_cards[character].end() && RandomRange(owned->second + 3) == 0) {
            rewards.insert((character << 16) | *it);
        }
    }
    catalog.Clear();
    return true;
}
