#include "input/menu_music.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "input/profile_menu.h"
#include "input/progress.h"
#include "core/sound.h"

bool CMenuMusic::Update() {
    guide.Update();
    if (!files.Count()) {
        return false;
    }
    return UpdateSelection();
}

bool CMenuMusic::UpdateSelection() {
    InputCounters& held = g_MenuController->held;
    if (grid.Update()) {
        if ((count & 1) && grid.vertical.index == rows - 1) {
            grid.horizontal.index = 0;
        }
        PlaySystemSound(kMenuMove);
    }
    if (held.buttons[0] == 1) {
        int index = grid.horizontal.index * rows + grid.vertical.index;
        if (GetGameProgress()->HasHeardTrack(files.paths[index].c_str())) {
            PlayStageTrack(files.paths[index].c_str());
        }
    } else if (held.buttons[2] == 1) {
        PlaySystemSound(kMenuConfirm);
        OpenMenu(new CProfileMenu);
    } else if (held.buttons[1] == 1 || KeyPressed(DIK_ESCAPE)) {
        PlaySystemSound(kMenuCancel);
        PlayStageTrack("data/bgm/op2.ogg");
        return false;
    }
    return true;
}

void CMenuMusic::Draw() {
    if (!files.Count()) {
        return;
    }
    const int& first = grid.vertical.first;
    float x = list->position.x + 4.0;
    float y = list->position.y;
    DrawMenuCursor(list->position.x + grid.horizontal.index * 256.0,
                   list->position.y + (grid.vertical.index - first) * 16.0, 256.0f);
    int visible = rows < kVisibleRows ? rows : kVisibleRows;
    for (int i = 0; i < visible; ++i) {
        float top = y + i * 16.0;
        files.DrawName(x, top, first + i);
        files.DrawName(x + 256.0, top, first + rows + i);
    }
    design.Draw();
    guide.Draw();
}
