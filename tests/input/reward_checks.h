#pragma once

#include "input/progress.h"
#include "battle/cards.h"
#include "core/random.h"
#include "game/state.h"

CardMap g_SystemCards;
static CardMap reward_definitions;
static int catalog_reads;
static int story_reads;
static int progress_saves;

void GameProgress::Save() {
    assert(rewards.empty());
    ++progress_saves;
}

void CardReader::ReadDeck(const char*, const char*, CardTextures*, CardMap*, const CardDeck&) {
    assert(false);
}

// Exercise the production catalog lookup with a small in-memory character table.
void CardReader::ReadAll(const char* name, const char* path, CardTextures* pool, CardMap* map) {
    assert(strcmp(name, "test") == 0);
    assert(map && map->empty());
    if (!strcmp(path, "data/csv/test/storySpell.csv")) {
        assert(!pool);
        ++story_reads;
        (*map)[110].name = "Hidden";
        (*map)[111].name = "First";
        (*map)[112].name = "Final";
        return;
    }
    assert(strcmp(path, "data/csv/test/spellcard.csv") == 0);
    if (pool) {
        LoadEditorCards(*map, *pool);
        return;
    }
    if (!reward_definitions.empty()) {
        *map = reward_definitions;
        return;
    }
    ++catalog_reads;
    for (int id = 1; id <= 33; ++id) {
        (*map)[id].name = "Card";
    }
}

static void TestStoryCardStats() {
    GameProgress& progress = *GetGameProgress();
    GameProgress::StoryCards& cards = progress.story_cards[kSanae];
    assert(cards.empty());
    StoryCardStats first = { kReimu, 0, 110, 0, 0, 0 };
    StoryCardStats second = { kReimu, 0, 111, 4, 1, 50 };
    cards.push_back(first);
    cards.push_back(second);
    cards.push_back(second);

    // Other modes and playback leave both counters untouched.
    g_GameMode = 3;
    progress.RecordStoryCard(kSanae, kReimu, 111);
    progress.CompleteStoryCard(kSanae, kReimu, 111, 60);
    g_GameMode = 0;
    SetReplayMode(2);
    progress.RecordStoryCard(kSanae, kReimu, 111);
    progress.CompleteStoryCard(kSanae, kReimu, 111, 60);
    assert(cards[1].attempts == 4 && cards[1].captures == 1 && cards[1].best_time == 50);

    SetReplayMode(1);
    progress.RecordStoryCard(kSanae, kMarisa, 111);
    progress.RecordStoryCard(kSanae, kReimu, 111);
    progress.CompleteStoryCard(kSanae, kReimu, 111, 30);
    assert(cards[1].attempts == 5 && cards[1].captures == 2 && cards[1].best_time == 50);
    progress.CompleteStoryCard(kSanae, kReimu, 111, 65);
    assert(cards[1].captures == 3 && cards[1].best_time == 65);
    assert(cards[0].attempts == 0 && cards[2].attempts == 4 && cards[2].captures == 1);
    SetReplayMode(0);
    cards.clear();
}

static void TestStageUnlocks() {
    GameProgress& progress = *GetGameProgress();
    SetReplayMode(2);
    progress.UnlockStage(4);
    assert(progress.stages.empty());
    SetReplayMode(0);
    progress.UnlockStage(4);
    progress.UnlockStage(4);
    assert(progress.stages.size() == 1 && progress.stages.count(4));
}

// A missing card or an early bonus changes how much of the random stream is used.
static void CheckNextRoll(unsigned seed, int count) {
    unsigned actual = RandomU32();
    SeedRandom(seed);
    for (int i = 0; i < count; ++i) {
        RandomU32();
    }
    assert(RandomU32() == actual);
}

static void TestRewardRolls(GameProgress& progress) {
    // Each pair of seeds yields a roll just below the threshold, then at it.
    const unsigned seeds[][2] = { {162, 218}, {115, 22}, {12, 107}, {227, 185}, {19, 72} };
    for (int i = 0; i < 5; ++i) {
        SeedRandom(seeds[i][0]);
        assert(progress.RollReward(static_cast<char>(i + 1)));
        SeedRandom(seeds[i][1]);
        assert(!progress.RollReward(static_cast<char>(i + 1)));
    }
    SeedRandom(9);
    assert(!progress.RollReward(-1) && !progress.RollReward(0) && !progress.RollReward(6));
    CheckNextRoll(9, 3);
}

static void TestRandomReward(GameProgress& progress) {
    assert(progress.characters.empty() && g_SystemCards.empty());
    SeedRandom(9);
    assert(!progress.QueueRandomReward() && progress.rewards.empty());
    CheckNextRoll(9, 1);

    for (int rarity = 1; rarity <= 5; ++rarity) {
        g_SystemCards[rarity].rarity = static_cast<char>(rarity);
        reward_definitions[100 + rarity].rarity = static_cast<char>(rarity);
    }
    progress.characters.push_back(kSanae);
    progress.characters.push_back(kReimu);
    // Matching system cards come first, followed by each character in roster order.
    struct Case {
        unsigned seed;
        int character;
        int id;
    } cases[] = {
        {79, kSanae, 101}, {50, GameProgress::kSystemCards, 2},
        {22, kReimu, 102}, {115, GameProgress::kSystemCards, 3},
        {184, GameProgress::kSystemCards, 3}, {170, kSanae, 104},
        {414, GameProgress::kSystemCards, 4}, {9, kSanae, 105}
    };
    for (int i = 0; i < 8; ++i) {
        SeedRandom(cases[i].seed);
        assert(progress.QueueRandomReward() && progress.rewards.size() == 1);
        assert(progress.rewards.count((cases[i].character << 16) | cases[i].id));
        CheckNextRoll(cases[i].seed, 2);
        progress.ClearRewards();
    }
    progress.characters.clear();
    g_SystemCards.clear();
    reward_definitions.clear();
}

static void TestSystemReward(GameProgress& progress) {
    g_SystemCards[3].reward_character = kSanae;
    g_SystemCards[2].reward_character = kSanae;
    SeedRandom(5);
    assert(!progress.QueueSystemReward(kReimu) && progress.rewards.empty());
    assert(progress.QueueSystemReward(kSanae) && progress.QueueSystemReward(kSanae));
    assert(progress.rewards.size() == 1);
    assert(progress.rewards.count((GameProgress::kSystemCards << 16) | 2));
    CheckNextRoll(5, 0);
    progress.ClearRewards();
    g_SystemCards.clear();
}

static void TestDeckRewards(GameProgress& progress) {
    CardDeck deck;
    deck.push_back(999);
    deck.push_back(100);
    CardDefinition& card = reward_definitions[100];
    for (int i = 0; i < 3; ++i) {
        card.rewards[i] = static_cast<short>(i + 1);
        card.reward_rarity[i] = 1;
    }
    GameProgress::CardCounts& owned = progress.character_cards[kSanae];
    owned[1] = 1;
    owned[2] = 0;
    owned[3] = 0;
    const unsigned owner = kSanae << 16;

    // Seed 10 grants the source card and passes the first two bonus rolls.
    // The first bonus is owned, and the second success ends the search.
    SeedRandom(10);
    assert(progress.QueueDeckRewards(kSanae, deck));
    assert(progress.rewards.size() == 2 && progress.rewards.count(owner | 100));
    assert(progress.rewards.count(owner | 2) && !owned[2]);
    CheckNextRoll(10, 3);
    progress.ClearRewards();
    SeedRandom(0);
    assert(progress.QueueDeckRewards(kSanae, deck) && progress.rewards.empty());
    CheckNextRoll(0, 4);

    // Missing IDs consume no draws. The three rolls as percentages are 30, 26,
    // and 29. Only the middle card has a reduced chance (1/4 instead of 1/3).
    deck.clear();
    deck.push_back(999);
    deck.push_back(2);
    deck.push_back(1);
    deck.push_back(3);
    SeedRandom(730);
    assert(progress.QueueWeightedRewards(kSanae, deck));
    assert(progress.rewards.size() == 2 && progress.rewards.count(owner | 3));
    assert(progress.rewards.count(owner | 2) && !owned.count(999));
    CheckNextRoll(730, 3);
    progress.ClearRewards();
    reward_definitions.clear();
    owned.clear();
}

static void TestRewardCards() {
    GameProgress& progress = *GetGameProgress();
    TestRewardRolls(progress);
    TestRandomReward(progress);
    TestSystemReward(progress);
    TestDeckRewards(progress);
    g_SystemCards[1].name = "System";
    progress.rewards.insert(1);
    progress.rewards.insert(2);
    progress.rewards.insert(99);  // Unknown ID counts as a row but contributes no text.
    progress.rewards.insert((1 << 16) | 1);
    progress.rewards.insert((GameProgress::kSystemCards << 16) | 1);
    progress.character_cards[0][1] = 4;
    std::string text = "discard";
    assert(progress.CollectRewards(text) == 5 && catalog_reads == 2);
    assert(text == "Card<br>Card<color FF8080> new</color><br>"
                   "Card<color FF8080> new</color><br>System<color FF8080> new</color><br>");
    assert(progress.rewards.empty() && progress.system_cards[1] == 1);
    assert(progress.character_cards[0].size() == 2 && progress.character_cards[0][1] == 5);
    assert(progress.character_cards[0][2] == 1 && progress.character_cards[1][1] == 1);
    progress.rewards.insert(2);
    progress.ClearRewards();
    assert(progress.rewards.empty() && progress.character_cards[0][2] == 1);
    g_SystemCards.clear();
}

static void TestRewardRows(Menu& menu) {
    for (int id = 1; id <= 33; ++id) {
        g_GameProgress.rewards.insert(id);
    }
    menu.BuildRewards();
    assert(progress_saves == 1 && catalog_reads == 3 && !reward_text.empty());
    assert(g_GameProgress.character_cards[0][33] == 1);
    unsigned first = g_RewardsTexture;
    assert(first && textures[first].live);
    drawing_rewards = true;
    menu.DrawRewards();
    assert(reward_draws == 32);
    menu.BuildRewards();
    assert(progress_saves == 2 && reward_text.empty() && !textures[first].live);
    menu.DrawRewards();
    assert(reward_draws == 32);
    drawing_rewards = false;
}
