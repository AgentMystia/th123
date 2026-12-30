#include "input/progress.h"
#include "input/progress_buffer.h"
#include "io/file.h"
#include "io/ini.h"
#include "core/compression.h"

void GameProgress::ReadLinkedProgress() {
    if (!g_Ini.Open("configex123.ini")) {
        return;
    }
    char path[MAX_PATH];
    g_Ini.ReadString("th105path", "path", path, MAX_PATH);
    strcat_s(path, MAX_PATH, "/score.dat");
    CFileReader file(path);
    if (!file.IsOpen()) {
        return;
    }

    ProgressBuffer records;
    ProgressBuffer packed;
    unsigned size = file.GetSize();
    file.Read(records.data, size);
    for (unsigned i = 0; i < size; ++i) {
        packed.data[i] = records.data[size - i - 1] ^ (i * 7);
    }
    if (!DecompressBlock(packed.data, size, records.data, ProgressBuffer::kCapacity)) {
        return;
    }

    unsigned version;
    records.Read(version);
    records.Read(cleared_difficulties);
    records.Read(story_clears);
    records.Read(story_enabled);
    records.Read(seen);

    unsigned count;
    records.Read(count);
    for (unsigned i = 0; i < count; ++i) {
        unsigned track;
        records.Read(track);
        heard_tracks.insert(track);
    }
    records.Read(count);
    for (unsigned i = 0; i < count; ++i) {
        unsigned stage;
        records.Read(stage);
        stages.insert(stage);
    }

    // Retain the local system cards and story-card statistics.
    records.Read(count);
    for (unsigned i = 0; i < count; ++i) {
        int card, copies;
        records.Read(card);
        records.Read(copies);
    }

    unsigned character_count;
    records.Read(character_count);
    for (unsigned id = 0; id < character_count; ++id) {
        records.Read(count);
        for (unsigned i = 0; i < count; ++i) {
            int card, copies;
            records.Read(card);
            records.Read(copies);
            CardCounts::iterator entry = character_cards[id].find(card);
            if (entry != character_cards[id].end()) {
                entry->second = max(entry->second, copies);
            }
        }
        records.Read(count);
        for (unsigned i = 0; i < count; ++i) {
            StoryCardStats stats;
            records.Read(stats);
        }
    }
}
