#include "input/profile_select.h"
#include "input/input_manager.h"
#include "input/progress.h"
#include "core/character_name.h"
#include <stdio.h>
#include <windows.h>

CProfileCharacterSelect::CProfileCharacterSelect(PlayerProfile* owner) {
    profile = owner;
    design.Load("data/profile/deck1/deck1.dat");
    for (int i = 0; i < kCharacterSlots + 1; ++i) {
        design.Find(anchors[i], i + 100);
    }
    anchors[kBack]->visible = true;

    count = static_cast<int>(GetGameProgress()->characters.size());
    last_row = (count + kColumns - 1) / kColumns - 1;
    // One extra row holds the Back command.
    grid.Bind(g_MenuController, kColumns, last_row + 2);

    for (int i = 0; i < count; ++i) {
        int id = GetGameProgress()->characters[i];
        char path[MAX_PATH];
        unsigned w, h;
        sprintf_s(path, sizeof(path), "data/profile/deck1/%02da_%s.bmp", id, CharacterName(id));
        name_textures[i] = g_TextureManager.Load(path, &w, &h);
        names[i].SetTexture(name_textures[i], 0, 0, w, h);
    }

    guide.Load(12);
    guide.visible = true;
    character = GetGameProgress()->characters[0];
    UpdatePortrait();
}

CProfileCharacterSelect::~CProfileCharacterSelect() {
    for (int i = 0; i < count; ++i) {
        g_TextureManager.Release(name_textures[i]);
    }
    g_TextureManager.Release(portrait_texture);
    design.Clear();
}
