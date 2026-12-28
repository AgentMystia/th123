#include "input/progress.h"
#include "battle/cards.h"
#include "core/character_name.h"
#include "input/profile.h"
#include "io/csv.h"

static __forceinline bool HasStoryCard(
    const GameProgress& progress, int character, const StoryCardStats& stats) {
    for (unsigned i = 0; i < progress.story_cards[character].size(); ++i) {
        if (stats.player_id == progress.story_cards[character][i].player_id &&
            stats.card_id == progress.story_cards[character][i].card_id) {
            return true;
        }
    }
    return false;
}

static __forceinline void ReadStoryCards(GameProgress& progress, int character) {
    progress.story_cards[character].clear();
    StoryCardStats stats;
    stats.attempts = 0;
    stats.captures = 0;
    stats.best_time = 0;
    Csv csv;
    std::string path = "data/csv/";
    path += CharacterName(character);
    path += "/story.csv";
    if (csv.Load(path.c_str())) {
        int stage_count = csv.ReadInt();
        csv.NextRow();
        for (int stage = 0; stage < stage_count; ++stage) {
            csv.ReadInt(); // Stage number.
            std::string name;
            csv.ReadString(name);
            stats.player_id = FindCharacterId(name);
            int rows = csv.ReadInt();
            csv.NextRow();
            for (int row = 0; row < rows; ++row) {
                for (int difficulty = 0; difficulty < 4; ++difficulty) {
                    stats.card_id = csv.ReadInt();
                    stats.difficulty = difficulty;
                    // Each owner/card pair remembers its first difficulty.
                    if (stats.card_id < 200 && !HasStoryCard(progress, character, stats)) {
                        progress.story_cards[character].push_back(stats);
                    }
                }
                csv.NextRow();
            }
        }
    }
}

void GameProgress::ResetDefaults() {
    PlayerProfile profile;
    profile.ResetDefaults();
    stages.clear();
    heard_tracks.clear();
    unknown_7c.clear();
    unknown_8c.clear();

    CardCatalog catalog;
    // Existing counts survive reinitialization of the shared table.
    for (CardMap::iterator it = g_SystemCards.begin(); it != g_SystemCards.end(); ++it) {
        system_cards.insert(std::make_pair(it->first, 0));
    }
    for (int character = 0; character < kPlayableCharacters; ++character) {
        CardCounts& cards = character_cards[character];
        cards.clear();
        catalog.LoadAll(character, false, false);
        for (CardMap::iterator it = catalog.definitions.begin();
             it != catalog.definitions.end(); ++it) {
            cards.insert(std::make_pair(it->first, 0));
        }
        catalog.Clear();

        // The character catalog wins ties. A shared card in any default deck
        // grants at least four copies, independent of its frequency in the deck.
        CardDeck deck;
        profile.LoadDefaultDeck(&deck, character);
        for (unsigned i = 0; i < deck.size(); ++i) {
            CardCounts::iterator owned = cards.find(deck[i]);
            if (owned != cards.end()) {
                ++owned->second;
            } else {
                owned = system_cards.find(deck[i]);
                if (owned != system_cards.end()) {
                    owned->second = max(owned->second, 4);
                }
            }
        }

        ReadStoryCards(*this, character);
    }

    ReadLinkedProgress();
    cleared_difficulties = 0;
    memset(story_clears, 0, sizeof(story_clears));
    memset(story_enabled, 0, sizeof(story_enabled));
    memset(seen, 0, sizeof(seen));
    RefreshUnlocks();
    loaded = true;
}
