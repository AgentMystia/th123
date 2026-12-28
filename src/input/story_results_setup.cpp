#include "input/story_results.h"
#include "input/progress.h"

ResultList::ResultList() {
    max_bytes = suffix_bytes = 0;
}

CMenuResult::CMenuResult() {
    g_RequestedMenu = kNoMenu;
    design.Load("data/menu/result/result.dat");
    design.Find(anchor, 100);
    anchor->visible = true;
    characters.clear();
    characters.push_back(kSanae);
    if (GetGameProgress()->story_enabled[kChirno]) {
        characters.push_back(kChirno);
    }
    if (GetGameProgress()->story_enabled[kMeirin]) {
        characters.push_back(kMeirin);
    }
    character_count = characters.size();
    character = characters[0];
    character_cursor.Bind(g_MenuController, MenuCursor::kHorizontal, character_count);
    memset(loaded, 0, sizeof(loaded));
    guide.Load(11);
    guide.visible = true;
    Refresh();
}

CMenuResult::~CMenuResult() {
    g_TextureManager.Release(portrait_texture);
    for (int i = 0; i < kPlayableCharacters; ++i) {
        results[i].Clear();
    }
    design.Clear();
}
