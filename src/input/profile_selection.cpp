#include "input/menu.h"
#include "input/menu_assets.h"
#include "input/file_list.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "core/sound.h"

MenuCursor g_ProfileCursor;

void Menu::OpenProfileList() {
    g_ProfileList.Refresh();
    g_ProfileCursor.Bind(g_MenuController, MenuCursor::kVertical, g_ProfileList.Count(),
                         CFileList::kRowsPerPage);
}

void Menu::DrawProfileList(bool show_cursor) {
    g_ProfileSeat.Draw(352.0f, 88.0f);
    if (show_cursor) {
        int selected = g_ProfileCursor.index - g_ProfileCursor.first;
        DrawMenuCursor(388.0f, 128.0f + selected * 16.0f, 256.0f);
    }
    for (unsigned i = 0; i < CFileList::kRowsPerPage; ++i) {
        g_ProfileList.DrawName(392.0f, 128.0f + i * 16.0f, g_ProfileCursor.first + i);
    }
}

DialogResult Menu::UpdateProfileList(std::string& file_name, std::string& display_name) {
    if (g_MenuController->held.horizontal == 1) {
        PlaySystemSound(kMenuMove);
        g_ProfileCursor.PageDown();
    } else if (g_MenuController->held.horizontal == -1) {
        PlaySystemSound(kMenuMove);
        g_ProfileCursor.PageUp();
    } else if (g_ProfileCursor.Update()) {
        PlaySystemSound(kMenuMove);
    }

    if (g_MenuController->held.buttons[0] == 1) {
        PlaySystemSound(kMenuConfirm);
        display_name = file_name = *g_ProfileList.Name(g_ProfileCursor.index);
        g_ProfileList.TrimName(display_name);
        return kDialogAccepted;
    }
    if (g_MenuController->held.buttons[1] == 1 || KeyPressed(DIK_ESCAPE)) {
        PlaySystemSound(kMenuCancel);
        return kDialogCanceled;
    }
    return kDialogWaiting;
}
