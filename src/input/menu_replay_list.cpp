#include "input/menu_replay.h"
#include "replay/replay.h"

void CMenuReplay::UpdatePath() {
    if (files.Count()) {
        g_TextureManager.Release(path_texture);
        char full[MAX_PATH];
        FormatPath(full);
        // The path display omits the leading "replay/" directory.
        path_texture = g_TextureManager.CreateText(full + 7, &font, 512, 32, NULL, NULL);
        path.SetTexture(path_texture, 0, 0, 480, 32);
    }
}

void CMenuReplay::Refresh() {
    unsigned previous = file_cursor.index;
    files.Refresh();
    if (files.Count()) {
        file_cursor.Bind(g_MenuController, MenuCursor::kVertical, files.Count(), kVisibleRows);
        int found = files.FindName(CurrentReplay()->filename);
        if (found >= 0) {
            file_cursor.index = found;
            if (found >= CFileList::kRowsPerPage) {
                file_cursor.first = found;
            }
        }
    } else {
        file_cursor.Bind(g_MenuController, MenuCursor::kVertical, 1, kVisibleRows);
    }
    // Reuse the prior row when possible, even if a named replay was found.
    if (previous < files.Count()) {
        file_cursor.index = previous;
        file_cursor.first = previous;
    }
    UpdatePath();
}
