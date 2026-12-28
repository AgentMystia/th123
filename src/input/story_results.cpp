#include "input/story_results.h"
#include "input/progress.h"
#include "core/character_name.h"

void CMenuResult::Draw() {
    if (portrait_texture) {
        portrait.Draw(-64.0f, 0.0f);
    }
    float x = anchor->position.x + 64.0;
    float y = anchor->position.y;
    DrawMenuCursor(x, (card_cursor.index - card_cursor.first) * 16.0 + y, 512.0f);
    for (unsigned i = 0; i < kVisibleRows; ++i) {
        results[character].DrawName(x, i * 16.0f + y, card_cursor.first + i);
    }
    design.Draw();
    guide.Draw();
}

void CMenuResult::Refresh() {
    g_TextureManager.Release(portrait_texture);
    portrait_texture = 0;
    const int& id = character;
    if (id != kPlayableCharacters) {
        char path[MAX_PATH];
        wsprintfA(path, "data/stand/%s.bmp", CharacterName(id));
        portrait_texture = g_TextureManager.Load(path, NULL, NULL);
        if (portrait_texture) {
            portrait.SetTexture(portrait_texture, 0, 0, 512, 480);
            portrait.SetColor(0xff808080);
        }
    }

    if (!loaded[character]) {
        loaded[character] = true;
        ResultList& list = results[character];
        list.character = character;
        list.Refresh();
    }
    if (results[character].Count()) {
        card_cursor.Bind(g_MenuController, MenuCursor::kVertical, results[character].Count(),
                         kVisibleRows);
    }
}

void CMenuResult::OnResume() {
    g_RequestedMenu = kNoMenu;
}
