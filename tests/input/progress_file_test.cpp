#include "input/progress.h"
#include "core/compression.h"
#include "io/game_config.h"

#include <assert.h>
#include <stdio.h>
#include <windows.h>

static int resets;
static int refreshes;

void GameProgress::ResetDefaults() {
    ++resets;
}

void GameProgress::RefreshUnlocks() {
    assert(!loaded);
    ++refreshes;
}

namespace {

const char kLocal[] = "score123.dat";
const char kLinked[] = "linked/score.dat";
const char kIni[] = "configex123.ini";

void WriteFileContents(const char* path, const char* text) {
    FILE* file = fopen(path, "wb");
    assert(file);
    assert(fputs(text, file) >= 0);
    assert(fclose(file) == 0);
}

void CheckMissingAndEmptyFiles() {
    GameProgress progress;
    assert(GetFileAttributesA(kLocal) == INVALID_FILE_ATTRIBUTES);
    progress.Save();
    assert(!progress.Load() && resets == 1);
    WriteFileContents(kLocal, "");
    assert(!progress.Load() && resets == 2);
    assert(refreshes == 0);
    assert(DeleteFileA(kLocal));
}

void SaveSample() {
    static GameProgress source;
    source.loaded = true;
    source.cleared_difficulties = 5;
    source.story_clears[kReimu] = 2;
    source.story_enabled[kSuwako] = true;
    source.seen[kMarisa] = true;
    source.heard_tracks.insert(32);
    source.heard_tracks.insert(11);
    source.stages.insert(17);
    source.system_cards[4] = 3;
    source.character_cards[kReimu][101] = 4;
    source.character_cards[kReimu][102] = 1;
    source.character_cards[kReimu][103] = 2;
    source.character_cards[kSuwako][200] = 3;
    StoryCardStats stats = { kMarisa, 1, 111, 9, 3, 413 };
    source.story_cards[kReimu].push_back(stats);
    stats.difficulty = 3;
    stats.attempts = 27;
    source.story_cards[kReimu].push_back(stats);
    stats.player_id = kSakuya;
    source.story_cards[kReimu].push_back(stats);
    SetStandalone(true);
    source.Save();
    SetStandalone(false);
}

void CheckLayout() {
    FILE* file = fopen(kLocal, "rb");
    assert(file);
    unsigned char saved[1024], compressed[1024];
    unsigned length = fread(saved, 1, sizeof(saved), file);
    assert(feof(file) && length);
    assert(fclose(file) == 0);
    for (unsigned i = 0; i < length; ++i) {
        compressed[length - 1 - i] = saved[i] ^ ((length - 1 - i) * 7);
    }
    unsigned words[256];
    unsigned bytes = DecompressBlock(compressed, length,
                                     reinterpret_cast<unsigned char*>(words), sizeof(words));
    assert(bytes == 4 * 92);
    assert(words[0] == 0x100d2 && words[1] == 5);
    assert(words[2] == 2 && words[11] == 0x01000000 && words[12] == 0x100);
    assert(words[17] == 2 && words[18] == 11 && words[19] == 32);
    assert(words[20] == 1 && words[21] == 17);
    assert(words[22] == 1 && words[23] == 4 && words[24] == 3);
    assert(words[25] == 20 && words[26] == 3 && words[27] == 101 && words[28] == 4);
    assert(words[33] == 3 && words[34] == kMarisa && words[39] == 413);
}

void CheckLoad() {
    GameProgress progress;
    progress.heard_tracks.insert(2);
    progress.stages.insert(3);
    progress.system_cards[9] = 1;
    progress.character_cards[kReimu][105] = 4;
    progress.character_cards[kMarisa][105] = 2;
    assert(progress.Load() && progress.loaded);
    assert(refreshes == 1 && resets == 2);
    assert(progress.cleared_difficulties == 5 && progress.story_clears[kReimu] == 2);
    assert(progress.story_enabled[kSuwako] && progress.seen[kMarisa]);
    assert(progress.heard_tracks.size() == 2 && progress.heard_tracks.count(32));
    assert(progress.stages.size() == 1 && progress.stages.count(17));
    assert(progress.system_cards.size() == 1 && progress.system_cards[4] == 3);
    assert(progress.character_cards[kReimu].size() == 3);
    assert(progress.character_cards[kMarisa].empty());
    assert(progress.character_cards[kSuwako][200] == 3);
    const GameProgress::StoryCards& cards = progress.story_cards[kReimu];
    assert(cards.size() == 2 && cards[0].player_id == kMarisa && cards[1].player_id == kSakuya);
    assert(cards[0].difficulty == 1 && cards[0].attempts == 9);
    assert(cards[0].captures == 3 && cards[0].best_time == 413);
    assert(cards[1].difficulty == 3 && cards[1].attempts == 27);
}

void CheckLinked() {
    GameProgress progress;
    progress.cleared_difficulties = 0;
    progress.stages.insert(1);
    progress.heard_tracks.insert(2);
    progress.system_cards[4] = 1;
    progress.character_cards[kReimu][101] = 2;
    progress.character_cards[kReimu][102] = 3;
    progress.character_cards[kSuwako][200] = 0;
    StoryCardStats local = { kSanae, 2, 120, 0, 0, 0 };
    progress.story_cards[kReimu].push_back(local);

    assert(GetFileAttributesA(kIni) == INVALID_FILE_ATTRIBUTES);
    progress.ReadLinkedProgress();
    assert(CreateDirectoryA("linked", 0));
    WriteFileContents(kIni, "[th105path]\r\npath=linked\r\n");
    progress.ReadLinkedProgress();
    WriteFileContents(kLinked, "");
    progress.ReadLinkedProgress();
    assert(progress.cleared_difficulties == 0 && progress.stages.size() == 1);
    assert(DeleteFileA(kLinked));
    assert(MoveFileA(kLocal, kLinked));
    progress.ReadLinkedProgress();
    assert(!progress.loaded && resets == 2 && refreshes == 1);
    assert(progress.cleared_difficulties == 5 && progress.story_enabled[kSuwako]);
    assert(progress.stages.size() == 2 && progress.stages.count(1) && progress.stages.count(17));
    assert(progress.heard_tracks.size() == 3 && progress.heard_tracks.count(2));
    assert(progress.system_cards[4] == 1);
    assert(progress.character_cards[kReimu].size() == 2);
    assert(progress.character_cards[kReimu][101] == 4 && progress.character_cards[kReimu][102] == 3);
    assert(progress.character_cards[kSuwako][200] == 3);
    assert(progress.story_cards[kReimu].size() == 1);
    assert(progress.story_cards[kReimu][0].player_id == kSanae);
    assert(DeleteFileA(kIni) && DeleteFileA(kLinked) && RemoveDirectoryA("linked"));
}

} // namespace

int main() {
    CheckMissingAndEmptyFiles();
    SaveSample();
    CheckLayout();
    CheckLoad();
    CheckLinked();
    return 0;
}
