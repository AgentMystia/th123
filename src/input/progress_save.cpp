#include "input/progress.h"
#include "input/progress_buffer.h"
#include "io/file.h"
#include "io/game_config.h"
#include "core/compression.h"

void GameProgress::Save() {
    if (!loaded) {
        return;
    }

    CFileWriter file("score123.dat");
    ProgressBuffer records;
    records.Write(GameVersion());
    records.Write(cleared_difficulties);
    records.Write(story_clears);
    records.Write(story_enabled);
    records.Write(seen);
    records.Write(heard_tracks.size());
    for (std::set<unsigned>::iterator i = heard_tracks.begin(); i != heard_tracks.end(); ++i) {
        records.Write(*i);
    }
    records.Write(stages.size());
    for (std::set<unsigned>::iterator i = stages.begin(); i != stages.end(); ++i) {
        records.Write(*i);
    }
    records.Write(system_cards.size());
    for (CardCounts::iterator i = system_cards.begin(); i != system_cards.end(); ++i) {
        records.Write(i->first);
        records.Write(i->second);
    }
    records.Write(kPlayableCharacters);
    for (int id = 0; id < kPlayableCharacters; ++id) {
        records.Write(character_cards[id].size());
        for (CardCounts::iterator i = character_cards[id].begin(); i != character_cards[id].end(); ++i) {
            records.Write(i->first);
            records.Write(i->second);
        }
        records.Write(story_cards[id].size());
        for (StoryCards::iterator i = story_cards[id].begin(); i != story_cards[id].end(); ++i) {
            records.Write(*i);
        }
    }

    ProgressBuffer packed;
    unsigned size = CompressBlock(records.data, records.offset, packed.data, ProgressBuffer::kCapacity);
    for (unsigned i = 0; i < size; ++i) {
        records.data[size - i - 1] = packed.data[i] ^ (i * 7);
    }
    file.Write(records.data, size);
}
