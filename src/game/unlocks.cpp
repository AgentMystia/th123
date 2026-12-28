#include "game/track_progress.h"
#include "io/game_config.h"

// VC8 inlines the range erase performed by both roster.clear() calls here.
// Keep other translation units free to share the ordinary out-of-line erase.
typedef std::vector<CharacterId> Roster;
template __forceinline Roster::iterator std::vector<CharacterId>::erase(
    Roster::iterator, Roster::iterator);

// Each key goes through the normal progress checks, in the original order.
static __forceinline void RegisterLinkedTracks(GameProgress& progress) {
    RegisterTrack(progress, "data/bgm/op.ogg");
    RegisterTrack(progress, "data/bgm/ta00.ogg");
    RegisterTrack(progress, "data/bgm/st00.ogg");
    RegisterTrack(progress, "data/bgm/ta01.ogg");
    RegisterTrack(progress, "data/bgm/ta03.ogg");
    RegisterTrack(progress, "data/bgm/st01.ogg");
    RegisterTrack(progress, "data/bgm/st02.ogg");
    RegisterTrack(progress, "data/bgm/ta05.ogg");
    RegisterTrack(progress, "data/bgm/ta08.ogg");
    RegisterTrack(progress, "data/bgm/st03.ogg");
    RegisterTrack(progress, "data/bgm/ta04.ogg");
    RegisterTrack(progress, "data/bgm/ta02.ogg");
    RegisterTrack(progress, "data/bgm/st04.ogg");
    RegisterTrack(progress, "data/bgm/ta07.ogg");
    RegisterTrack(progress, "data/bgm/st05.ogg");
    RegisterTrack(progress, "data/bgm/st06.ogg");
    RegisterTrack(progress, "data/bgm/ta06.ogg");
    RegisterTrack(progress, "data/bgm/sr.ogg");
    RegisterTrack(progress, "data/bgm/st10.ogg");
    RegisterTrack(progress, "data/bgm/st11.ogg");
    RegisterTrack(progress, "data/bgm/st12.ogg");
    RegisterTrack(progress, "data/bgm/st13.ogg");
    RegisterTrack(progress, "data/bgm/st14.ogg");
    RegisterTrack(progress, "data/bgm/st15.ogg");
    RegisterTrack(progress, "data/bgm/st16.ogg");
    RegisterTrack(progress, "data/bgm/st17.ogg");
    RegisterTrack(progress, "data/bgm/st18.ogg");
    RegisterTrack(progress, "data/bgm/st19.ogg");
    RegisterTrack(progress, "data/bgm/st20.ogg");
    RegisterTrack(progress, "data/bgm/st21.ogg");
    RegisterTrack(progress, "data/bgm/st22.ogg");
}

void GameProgress::RefreshUnlocks() {
    story_enabled[kSanae] = true;
    seen[kReimu] = true;
    seen[kMarisa] = true;
    seen[kSanae] = true;
    seen[kChirno] = true;
    seen[kMeirin] = true;
    stages.insert(31);
    stages.insert(10);
    stages.insert(11);

    if (story_clears[kSanae])
        story_enabled[kChirno] = true;
    if (story_clears[kChirno])
        story_enabled[kMeirin] = true;

    if (IsStandalone()) {
        // Alice and Patchouli keep their existing progress in standalone mode.
        seen[kSakuya] = false;
        seen[kYoumu] = false;
        seen[kRemilia] = false;
        seen[kYuyuko] = false;
        seen[kYukari] = false;
        seen[kSuika] = false;
        seen[kUdonge] = false;
        seen[kAya] = false;
        seen[kKomachi] = false;
        seen[kIku] = false;
        seen[kTenshi] = false;

        stages.erase(0);
        stages.erase(1);
        stages.erase(2);
        stages.erase(3);
        stages.erase(4);
        stages.erase(5);
        stages.erase(12);
        stages.erase(15);
        stages.erase(16);
        stages.erase(17);
        stages.erase(18);
    } else {
        std::memset(seen, 1, kSanae);
        const char unlocked[] = { 0, 1, 2, 3, 4, 5, 10, 11, 12, 13, 14, 15, 16, 17, 18 };
        for (size_t i = 0; i < sizeof(unlocked) / sizeof(unlocked[0]); ++i)
            stages.insert(unlocked[i]);

        RegisterLinkedTracks(*this);
    }

    // Rebuild both selection lists in character ID order.
    characters.clear();
    story_characters.clear();
    for (int id = 0; id < kPlayableCharacters; ++id) {
        if (story_enabled[id])
            story_characters.push_back(static_cast<CharacterId>(id));
        if (seen[id])
            characters.push_back(static_cast<CharacterId>(id));
    }
}
