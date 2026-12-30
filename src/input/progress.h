#pragma once

#include <map>
#include <set>
#include <string>
#include <vector>
#include "layout.h"
#include "core/card_deck.h"
#include "core/character_id.h"

struct StoryCardStats {
    int player_id;
    unsigned int difficulty;
    int card_id;
    int attempts;
    int captures;
    int best_time;
};

// The character selector indexes the unlocked roster in display order.
struct GameProgress {
    enum { kSystemCards = kPlayableCharacters };
    typedef std::map<int, int> CardCounts;
    // High word is the character (20 for system cards), low word is the card ID.
    typedef std::set<unsigned> Rewards;

    typedef std::vector<StoryCardStats> StoryCards;

    GameProgress() { loaded = false; }

    // The caller supplies a nonnegative character ID.
    void MarkCharacterSeen(int id);
    void MarkTrackHeard(const char* path);
    bool HasHeardTrack(const char* path);
    void UnlockStage(int stage);
    bool HasStage(int stage);
    void ResetDefaults();
    // Both readers assume trusted progress files with complete, bounded records.
    void ReadLinkedProgress();
    void RefreshUnlocks();
    void CompleteStory(int character, int difficulty);
    void ClearRewards();
    bool RollReward(char rarity);
    bool QueueRandomReward();
    bool QueueSystemReward(int character);
    bool QueueDeckRewards(int character, const CardDeck& deck);
    bool QueueWeightedRewards(int character, const CardDeck& deck);

    // In story mode opponent_id selects the human player's table of opposing cards.
    void RecordStoryCard(int opponent_id, int player_id, int card_id);
    void CompleteStoryCard(int opponent_id, int player_id, int card_id, int time);

    // Credit pending cards, build the display text and consume the pending set.
    int CollectRewards(std::string& text);
    bool Load();
    void Save();

    bool loaded;
    unsigned int cleared_difficulties;
    unsigned char story_clears[kPlayableCharacters];
    bool story_enabled[kPlayableCharacters];
    bool seen[kPlayableCharacters];
    std::set<unsigned> heard_tracks;
    std::set<unsigned> stages;
    std::vector<CharacterId> story_characters;
    std::vector<CharacterId> characters;
    std::vector<unsigned> unknown_7c;
    std::vector<unsigned> unknown_8c;
    CardCounts system_cards;
    CardCounts character_cards[kSystemCards];
    Rewards rewards;
    StoryCards story_cards[kPlayableCharacters];
};

TH123_SIZE(StoryCardStats, 0x18);
TH123_OFFSET(StoryCardStats, difficulty, 0x04);
TH123_OFFSET(StoryCardStats, card_id, 0x08);
TH123_OFFSET(StoryCardStats, attempts, 0x0c);
TH123_OFFSET(StoryCardStats, best_time, 0x14);
TH123_SIZE(GameProgress, 0x2e4);
TH123_OFFSET(GameProgress, cleared_difficulties, 0x04);
TH123_OFFSET(GameProgress, story_clears, 0x08);
TH123_OFFSET(GameProgress, story_enabled, 0x1c);
TH123_OFFSET(GameProgress, seen, 0x30);
TH123_OFFSET(GameProgress, heard_tracks, 0x44);
TH123_OFFSET(GameProgress, stages, 0x50);
TH123_OFFSET(GameProgress, story_characters, 0x5c);
TH123_OFFSET(GameProgress, characters, 0x6c);
TH123_OFFSET(GameProgress, system_cards, 0x9c);
TH123_OFFSET(GameProgress, character_cards, 0xa8);
TH123_OFFSET(GameProgress, rewards, 0x198);
TH123_OFFSET(GameProgress, story_cards, 0x1a4);

extern GameProgress g_GameProgress;
GameProgress* GetGameProgress();
