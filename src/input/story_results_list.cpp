#include "input/story_results.h"
#include "input/progress.h"
#include "battle/cards.h"

void ResultList::Refresh() {
    names.clear();
    labels.clear();
    opponents.clear();
    // The original leaves difficulties intact. The menu populates each list once.
    cards.clear();

    char difficulty[4][2] = { "E", "N", "H", "L" };
    char text[1024];
    CardCatalog catalog;
    unsigned opponent = kPlayableCharacters;
    for (unsigned i = 0; i < GetGameProgress()->story_cards[character].size(); ++i) {
        StoryCardStats& row = GetGameProgress()->story_cards[character][i];
        if (static_cast<unsigned>(row.player_id) != opponent) {
            opponent = row.player_id;
            catalog.LoadAll(opponent, true, false);
        }
        CardDefinition* card = catalog.Find(row.card_id);
        if (card) {
            if (row.attempts) {
                sprintf_s(text, sizeof(text), "%-46s %s  %03d/%03d  Time %02d.%02d",
                          card->name.c_str(), difficulty[row.difficulty], row.captures,
                          row.attempts, row.best_time / 60, (row.best_time * 100 / 60) % 100);
                cards.push_back(static_cast<short>(row.card_id));
            } else {
                sprintf_s(text, sizeof(text), "<color 808080>？？？？？？？？？？？？？？？？</color>");
                cards.push_back(-1);
            }
            names.push_back(text);
            labels.push_back(text);
            opponents.push_back(opponent);
            difficulties.push_back(row.difficulty);
        }
    }
    catalog.Clear();
    BuildLabels();
}
