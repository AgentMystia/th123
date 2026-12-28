#include "battle/cards.h"
#include "io/csv.h"

#include <set>
#include <windows.h>

namespace {

enum { kPageRows = 16, kRowHeight = 16 };

// Definition tables have fifteen columns. Reward IDs alternate with their roll levels.
__forceinline int ReadCard(Csv& csv, CardDefinition& card) {
    const int id = csv.ReadInt();
    csv.ReadString(card.name);
    card.type = static_cast<char>(csv.ReadInt());
    card.cost = static_cast<unsigned short>(csv.ReadInt());
    csv.ReadString(card.description);
    card.story_duration = static_cast<short>(csv.ReadInt());
    card.rarity = static_cast<char>(csv.ReadInt());
    card.rewards[0] = static_cast<short>(csv.ReadInt());
    card.reward_rarity[0] = static_cast<char>(csv.ReadInt());
    card.rewards[1] = static_cast<short>(csv.ReadInt());
    card.reward_rarity[1] = static_cast<char>(csv.ReadInt());
    card.rewards[2] = static_cast<short>(csv.ReadInt());
    card.reward_rarity[2] = static_cast<char>(csv.ReadInt());
    card.reward_character = csv.ReadInt();
    card.display_order = static_cast<short>(csv.ReadInt());
    return id;
}

// A null selection loads every row. Without textures the game ignores selection.
__forceinline void ReadDefinitions(Csv& csv, const char* name, CardTextures* textures,
                                   CardMap* definitions, std::set<short>* selected,
                                   std::string& names) {
    int count = 0;
    bool next;
    do {
        CardDefinition card;
        const int id = ReadCard(csv, card);
        if (textures) {
            if (!selected || selected->find(static_cast<short>(id)) != selected->end()) {
                char file[MAX_PATH];
                wsprintfA(file, "data/card/%s/card%03d.bmp", name, id);
                textures->push_back(g_TextureManager.Load(file, &g_CardWidth, &g_CardHeight));
                card.image = textures->back();
                names += card.name + "<br>";
                card.text_y = count * kRowHeight;
                ++count;
                definitions->insert(std::pair<int, CardDefinition>(id, card));
            }
            next = csv.NextRow();
            // Flush even if the last row was filtered out. At that point a
            // complete page may already have been emitted.
            if (count == kPageRows || !next) {
                TextureHandle page = g_TextureManager.CreateText(
                    names.c_str(), &g_CardFont, 512, 256, 0, 0);
                textures->push_back(page);
                // The last count entries belong to the page just rendered.
                CardMap::reverse_iterator it = definitions->rbegin();
                for (int i = 0; i < count; ++i) {
                    (it++)->second.text = page;
                }
                names = "";
                count = 0;
            }
        } else {
            definitions->insert(std::pair<int, CardDefinition>(id, card));
            next = csv.NextRow();
        }
    } while (next);
}

} // namespace

void CardReader::ReadDeck(const char* name, const char* path, CardTextures* textures,
                          CardMap* definitions, const CardDeck& deck) {
    Csv csv;
    csv.Load(path);
    std::set<short> selected;
    for (unsigned int i = 0; i < deck.size(); ++i) {
        selected.insert(deck[i]);
    }
    std::string names;
    ReadDefinitions(csv, name, textures, definitions, &selected, names);
}

void CardReader::ReadAll(const char* name, const char* path, CardTextures* textures,
                         CardMap* definitions) {
    Csv csv;
    csv.Load(path);
    std::string names;
    ReadDefinitions(csv, name, textures, definitions, 0, names);
}
