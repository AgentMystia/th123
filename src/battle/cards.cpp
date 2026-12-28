#include "battle/cards.h"
#include "core/character_name.h"
#include "core/random.h"

#include <cstring>

void BattleDeck::ReleaseCards() {
    Clear();
}

void BattleDeck::IndexSkills() {
    std::memset(skill_cards, 0, sizeof(skill_cards));
    for (CardDeck::iterator it = initial.begin(); it != initial.end(); ++it) {
        int id = *it;
        CardDefinition* card = Find(id);
        if (card && card->type == CardDefinition::kSkill) {
            skill_cards[card->cost] = static_cast<unsigned char>(*it);
        }
    }
}

short BattleDeck::Draw() {
    if (!pile.empty()) {
        short id = pile.front();
        pile.pop_front();
        return id;
    }
    return -1;
}

bool BattleDeck::Load(int character, bool story, bool all) {
    if (all) {
        if (!LoadAll(character, story, true)) {
            return false;
        }
    } else {
        if (!LoadDeck(character, story, initial)) {
            return false;
        }
    }
    IndexSkills();
    return true;
}

void BattleDeck::Shuffle() {
    int count = pile.size();
    if (!count) {
        return;
    }
    // Every step moves a randomly chosen card to the front. The number of
    // random draws stays the same for all nonempty decks.
    for (int i = 0; i < kShuffleSteps; ++i) {
        CardDeck::iterator it = pile.begin();
        it += RandomRange(count);
        short id = *it;
        pile.erase(it);
        pile.push_front(id);
    }
}

void BattleDeck::Return(short id) {
    pile.push_front(id);
}

CardDefinition* CardCatalog::Find(int id) {
    CardMap::iterator it = definitions.find(id);
    if (it != definitions.end()) {
        return &it->second;
    }
    it = g_SystemCards.find(id);
    if (it != g_SystemCards.end()) {
        return &it->second;
    }
    return 0;
}

void CardCatalog::Clear() {
    for (CardTextures::iterator it = textures.begin(); it != textures.end(); ++it) {
        g_TextureManager.Release(*it);
    }
    textures.clear();
    definitions.clear();
}

bool CardCatalog::LoadDeck(int character, bool story, const CardDeck& deck) {
    Clear();
    char path[MAX_PATH];
    if (story) {
        wsprintfA(path, "data/csv/%s/storySpell.csv", CharacterName(character));
    } else {
        wsprintfA(path, "data/csv/%s/spellcard.csv", CharacterName(character));
    }
    ReadDeck(CharacterName(character), path, &textures, &definitions, deck);
    return true;
}

bool CardCatalog::LoadAll(int character, bool story, bool load_textures) {
    Clear();
    char path[MAX_PATH];
    if (story) {
        wsprintfA(path, "data/csv/%s/storySpell.csv", CharacterName(character));
    } else {
        wsprintfA(path, "data/csv/%s/spellcard.csv", CharacterName(character));
    }
    if (load_textures) {
        ReadAll(CharacterName(character), path, &textures, &definitions);
    } else {
        ReadAll(CharacterName(character), path, 0, &definitions);
    }
    return true;
}

void BattleDeck::Reset(bool competitive) {
    pile = initial;
    if (competitive) {
        if (pile.size() != kDeckSize) {
            pile.clear();
        } else {
            for (int i = 0; i < kDeckSize; ++i) {
                int count = 0;
                for (int j = 0; j < kDeckSize; ++j) {
                    if (pile[i] == pile[j]) {
                        ++count;
                    }
                }
                if (count >= kMaxCopies + 1) {
                    pile.clear();
                    break;
                }
            }
        }
        Shuffle();
    }
}

void BattleDeck::SetDeck(const CardDeck* cards) {
    if (cards) {
        initial = *cards;
        pile = *cards;
    }
}
