#include "game/state.h"
#include "core/resource_key.h"
#include "input/progress.h"
#include "io/game_config.h"

#include <algorithm>
#include <assert.h>

namespace {

// Like the game's global, this begins with zeroed progress flags.
GameProgress progress;

template<size_t N>
void CheckRoster(const std::vector<CharacterId>& value, const CharacterId (&expected)[N]) {
    assert(value.size() == N);
    assert(std::equal(value.begin(), value.end(), expected));
}

template<size_t N>
void CheckStages(const unsigned int (&expected)[N]) {
    assert(progress.stages.size() == N);
    assert(std::equal(progress.stages.begin(), progress.stages.end(), expected));
}

void CheckStandalone() {
    SetStandalone(true);
    progress.RefreshUnlocks();
    const CharacterId defaults[] = {kReimu, kMarisa, kSanae, kChirno, kMeirin};
    const CharacterId first[] = {kSanae};
    const unsigned int initial[] = {10, 11, 31};
    CheckRoster(progress.characters, defaults);
    CheckRoster(progress.story_characters, first);
    CheckStages(initial);
    assert(progress.heard_tracks.empty());

    // Even the high bit counts. Enabling Chirno's story does not clear it.
    progress.story_clears[kSanae] = 0x80;
    progress.RefreshUnlocks();
    const CharacterId second[] = {kSanae, kChirno};
    CheckRoster(progress.story_characters, second);
    progress.story_clears[kChirno] = 1;
    progress.seen[kAlice] = progress.seen[kPatchouli] = true;
    progress.seen[kSakuya] = progress.seen[kRemilia] = true;
    progress.seen[kUtsuho] = true;
    progress.stages.insert(12);
    progress.stages.insert(34);
    progress.RefreshUnlocks();
    const CharacterId story[] = {kSanae, kChirno, kMeirin};
    const CharacterId retained[] = {
        kReimu, kMarisa, kAlice, kPatchouli, kSanae, kChirno, kMeirin, kUtsuho
    };
    const unsigned int stages[] = {10, 11, 31, 34};
    CheckRoster(progress.story_characters, story);
    CheckRoster(progress.characters, retained);
    CheckStages(stages);
}

void CheckLinked() {
    SetStandalone(false);
    SetReplayMode(2);
    progress.RefreshUnlocks();
    assert(progress.heard_tracks.empty());
    const unsigned int linked[] = {0, 1, 2, 3, 4, 5, 10, 11, 12, 13, 14, 15, 16, 17, 18, 31, 34};
    CheckStages(linked);
    assert(progress.characters.size() == 19);
    for (int i = 0; i < 19; ++i) {
        assert(progress.characters[i] == i);
    }

    // The code tests only the presence of a session. There is no traffic.
    int token;
    g_Network = reinterpret_cast<CNetworkBase*>(&token);
    SetReplayMode(0);
    progress.RefreshUnlocks();
    assert(progress.heard_tracks.empty());
    g_Network = 0;
    SetReplayMode(1);
    progress.RefreshUnlocks();
    const char first[] = "data/bgm/op.ogg";
    const char last[] = "data/bgm/st22.ogg";
    assert(progress.heard_tracks.size() == 31);
    assert(progress.heard_tracks.count(ResourceKey(first, sizeof(first) - 1)));
    assert(progress.heard_tracks.count(ResourceKey(last, sizeof(last) - 1)));
    progress.MarkTrackHeard(first);
    progress.RefreshUnlocks();
    assert(progress.heard_tracks.size() == 31 && progress.characters.size() == 19);

    // Returning to standalone removes the linked-only stages, not prior keys.
    SetStandalone(true);
    progress.RefreshUnlocks();
    const unsigned int retained[] = {10, 11, 13, 14, 31, 34};
    CheckStages(retained);
    assert(progress.heard_tracks.size() == 31);
    assert(progress.characters.size() == 8);
}

} // namespace

int main() {
    CheckStandalone();
    CheckLinked();
    return 0;
}
