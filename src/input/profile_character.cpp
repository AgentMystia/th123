#include "input/profile_select.h"
#include "input/profile.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/progress.h"
#include "input/deck_edit.h"
#include "core/sound.h"
#include "core/character_name.h"

static void ReleaseAndClear(TextureHandle& texture) {
    g_TextureManager.Release(texture);
    texture = 0;
}

void CProfileCharacterSelect::UpdatePortrait() {
    ReleaseAndClear(portrait_texture);
    if (character != -1) {
        char path[MAX_PATH];
        wsprintfA(path, "data/stand/%s.bmp", CharacterName(character));
        portrait_texture = g_TextureManager.Load(path, NULL, NULL);
        if (portrait_texture) {
            portrait.SetTexture(portrait_texture, 0, 0, 512, 480);
            portrait.SetColor(0xff808080);
        }
    }
}

bool CProfileCharacterSelect::Update() {
    guide.Update();
    if (g_MenuController->held.buttons[0] == 1) {
        PlaySystemSound(kMenuConfirm);
        if (grid.vertical.index > last_row) {
            return false;
        }
        OpenMenu(new CProfileDeckEdit(profile, character, &portrait));
        return true;
    }
    if (g_MenuController->held.buttons[1] == 1 || KeyPressed(DIK_ESCAPE)) {
        PlaySystemSound(kMenuCancel);
        return false;
    }

    if (grid.Update()) {
        PlaySystemSound(kMenuMove);
        if (grid.vertical.index > last_row) {
            grid.horizontal.index = 0;
            character = -1;
            UpdatePortrait();
            return true;
        }

        if (grid.vertical.index == last_row) {
            int remainder = count % kColumns;
            if (remainder == 1) {
                grid.horizontal.index = 0;
            } else if (remainder == 2 && grid.horizontal.index == 2) {
                grid.horizontal.index = MenuInput()->held.horizontal > 0 ? 0 : 1;
            }
        }
        character = GetGameProgress()->characters[grid.vertical.index * kColumns
                                                  + grid.horizontal.index];
        UpdatePortrait();
    }
    return true;
}

void CProfileCharacterSelect::Draw() {
    if (portrait_texture) {
        portrait.Draw(-64.0f, 0.0f);
    }
    if (grid.vertical.index > last_row) {
        DrawMenuCursor(anchors[kBack]->position.x, anchors[kBack]->position.y + 5.0f, 256.0f);
    } else {
        DrawMenuCursor(anchors[SelectedSlot()]->position.x,
                       anchors[SelectedSlot()]->position.y + 5.0f, 256.0f);
    }
    for (int i = 0; i < count; ++i) {
        names[i].Draw(anchors[i]->position.x, anchors[i]->position.y);
    }
    design.Draw();
    DrawProfile(profile, 0.0f, 0.0f);
    guide.Draw();
}
