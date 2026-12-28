#include "input/progress.h"
#include "battle/cards.h"

// Mark the first copy of a card and credit every copy to the same collection.
static __forceinline void AddCard(GameProgress::CardCounts& cards, const int& id,
                                  std::string& text) {
    GameProgress::CardCounts::const_iterator found = cards.find(id);
    if (found == cards.end()) {
        cards.insert(std::make_pair(id, 0));
    }
    if (cards.find(id)->second++ == 0) {
        text += "<color FF8080> new</color>";
    }
}

int GameProgress::CollectRewards(std::string& text) {
    CardCatalog catalog;
    int loaded = -1;
    text = "";
    for (Rewards::iterator it = rewards.begin(); it != rewards.end(); ++it) {
        int character = *it >> 16;
        if (character != loaded) {
            catalog.Clear();
            if (character != kSystemCards) {
                catalog.LoadAll(character, false, false);
            }
            loaded = character;
        }

        int id = *it & 0xffff;
        CardDefinition* card = catalog.Find(id);
        if (card) {
            text += card->name;
            if (character != kSystemCards) {
                AddCard(character_cards[character], id, text);
            } else {
                AddCard(system_cards, id, text);
            }
            text += "<br>";
        }
    }

    // Missing definitions still count toward the number of rows to draw.
    int count = static_cast<int>(rewards.size());
    rewards.clear();
    catalog.Clear();
    return count;
}

void GameProgress::ClearRewards() {
    rewards.clear();
}
