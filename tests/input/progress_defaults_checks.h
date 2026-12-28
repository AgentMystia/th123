#pragma once

#include "io/game_config.h"

static bool loading_defaults;
static int default_decks;
static int default_catalogs;
static int default_stories;
static int linked_reads;

// The linked game's score file stays outside the test. Observe the prepared
// collections and mark an imported count before unlocks are rebuilt.
void GameProgress::ReadLinkedProgress() {
    assert(loading_defaults && !loaded);
    assert(default_decks == 100 && default_catalogs == 20 && default_stories == 20);
    assert(unknown_7c.empty() && unknown_8c.empty());
    assert(heard_tracks.empty() && stages.empty());
    assert(cleared_difficulties == 7 && story_clears[0] == 7);
    assert(system_cards[1] == 4 && system_cards[2] == 9 && !system_cards[110]);
    system_cards[1] = 5;
    ++linked_reads;
}

static bool DefaultTable(const char* path, std::string& rows) {
    assert(!strncmp(path, "data/csv/p", 10));
    const char* name = strrchr(path, '/');
    if (!strcmp(name, "/deck.csv")) {
        ++default_decks;
        rows = "110,110,110,111,1,2,9,9,9,9,9,9,9,9,9,9,9,9,9,9\n";
    } else if (!strcmp(name, "/spellcard.csv")) {
        ++default_catalogs;
        rows = "110,First,2,1,Card,0,3,-1,0,-1,0,-1,0,-1,0\n"
               "111,Second,2,1,Card,0,3,-1,0,-1,0,-1,0,-1,1\n"
               "112,Third,2,1,Card,0,3,-1,0,-1,0,-1,0,-1,2\n";
    } else {
        assert(!strcmp(name, "/story.csv"));
        ++default_stories;
        if (strcmp(path, "data/csv/p0/story.csv"))
            return false;
        rows = "3\n"
               "1,p3,2\n101,101,102,200\n201,103,103,101\n"
               "2,p4,1\n102,200,200,102\n"
               "3,p3,1\n444,444,102,104\n";
    }
    return true;
}

static void CheckProgressDefaults() {
    GameProgress progress;
    progress.cleared_difficulties = 7;
    memset(progress.story_clears, 7, sizeof(progress.story_clears));
    memset(progress.story_enabled, 1, sizeof(progress.story_enabled));
    memset(progress.seen, 1, sizeof(progress.seen));
    progress.stages.insert(99);
    progress.heard_tracks.insert(99);
    progress.unknown_7c.push_back(99);
    progress.unknown_8c.push_back(99);
    g_SystemCards[1].name = "Shared";
    g_SystemCards[2].name = "Already owned";
    g_SystemCards[110].name = "Shadowed by character card";
    progress.system_cards[2] = 9;

    for (int i = 0; i < kPlayableCharacters; ++i) {
        char name[16];
        wsprintfA(name, "p%d", i);
        g_CharacterNames[i] = name;
        progress.character_cards[i][999] = 1;
        progress.story_cards[i].push_back(StoryCardStats());
    }
    SetStandalone(true);
    loading_defaults = true;
    progress.ResetDefaults();
    loading_defaults = false;
    SetStandalone(false);
    assert(linked_reads == 1 && progress.loaded && !progress.cleared_difficulties);
    assert(progress.system_cards.size() == 3 && progress.system_cards[1] == 5);
    assert(progress.story_characters.size() == 1 && progress.story_characters[0] == kSanae);
    assert(progress.stages.size() == 3 && progress.stages.count(31));
    for (int i = 0; i < kPlayableCharacters; ++i) {
        assert(!progress.story_clears[i]);
        GameProgress::CardCounts& cards = progress.character_cards[i];
        assert(cards.size() == 3 && cards[110] == 3 && cards[111] == 1 && !cards[112]);
        if (i)
            assert(progress.story_cards[i].empty());
    }
    const GameProgress::StoryCards& story = progress.story_cards[0];
    assert(story.size() == 5);
    const int owners[] = {3, 3, 3, 4, 3};
    const int ids[] = {101, 102, 103, 102, 104};
    const unsigned difficulty[] = {0, 2, 1, 0, 3};
    for (unsigned i = 0; i < story.size(); ++i) {
        assert(story[i].player_id == owners[i] && story[i].card_id == ids[i]);
        assert(story[i].difficulty == difficulty[i]);
        assert(!story[i].attempts && !story[i].captures && !story[i].best_time);
    }
    // Two owners share ID 102. Only the matching owner's statistics change.
    g_GameMode = kStoryMode;
    progress.RecordStoryCard(0, 4, 102);
    progress.RecordStoryCard(0, 4, 102);
    progress.CompleteStoryCard(0, 4, 102, 245);
    progress.CompleteStoryCard(0, 4, 102, 197);
    g_ReplayMode = 2;
    progress.RecordStoryCard(0, 3, 102);
    progress.CompleteStoryCard(0, 4, 102, 999);
    g_ReplayMode = 0;
    assert(!story[1].attempts && !story[1].captures && !story[1].best_time);
    assert(story[3].attempts == 2 && story[3].captures == 2 && story[3].best_time == 245);
    g_SystemCards.clear();
}
