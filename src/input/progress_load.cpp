#include "input/progress.h"
#include "input/progress_buffer.h"
#include "io/file.h"
#include "core/compression.h"

bool GameProgress::Load() {
    CFileReader file("score123.dat");
    if (!file.IsOpen()) {
        ResetDefaults();
        return false;
    }

    ProgressBuffer records;
    ProgressBuffer packed;
    unsigned size = file.GetSize();
    file.Read(records.data, size);
    for (unsigned i = 0; i < size; ++i) {
        packed.data[i] = records.data[size - i - 1] ^ (i * 7);
    }
    if (!DecompressBlock(packed.data, size, records.data, ProgressBuffer::kCapacity)) {
        ResetDefaults();
        return false;
    }

    unsigned version;
    records.Read(version);
    records.Read(cleared_difficulties);
    records.Read(story_clears);
    records.Read(story_enabled);
    records.Read(seen);

    unsigned count;
    heard_tracks.clear();
    records.Read(count);
    for (unsigned i = 0; i < count; ++i) {
        unsigned track;
        records.Read(track);
        heard_tracks.insert(track);
    }
    stages.clear();
    records.Read(count);
    for (unsigned i = 0; i < count; ++i) {
        unsigned stage;
        records.Read(stage);
        stages.insert(stage);
    }
    system_cards.clear();
    records.Read(count);
    for (unsigned i = 0; i < count; ++i) {
        int card, copies;
        records.Read(card);
        records.Read(copies);
        system_cards.insert(std::make_pair(card, copies));
    }

    unsigned character_count;
    records.Read(character_count);
    for (unsigned id = 0; id < character_count; ++id) {
        character_cards[id].clear();
        records.Read(count);
        for (unsigned i = 0; i < count; ++i) {
            int card, copies;
            records.Read(card);
            records.Read(copies);
            character_cards[id].insert(std::make_pair(card, copies));
        }

        story_cards[id].clear();
        records.Read(count);
        for (unsigned i = 0; i < count; ++i) {
            StoryCardStats stats;
            records.Read(stats);
            // Keep the first entry for this player and card, regardless of difficulty.
            bool duplicate = false;
            for (unsigned j = 0; j < story_cards[id].size(); ++j) {
                if (stats.player_id == story_cards[id][j].player_id &&
                    stats.card_id == story_cards[id][j].card_id) {
                    duplicate = true;
                    break;
                }
            }
            if (!duplicate) {
                story_cards[id].push_back(stats);
            }
        }
    }

    RefreshUnlocks();
    loaded = true;
    return true;
}
