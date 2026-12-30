#include "input/menu_music.h"

MusicList::MusicList() {
    suffix_bytes = 0;
    max_bytes = 0;
}

CMenuMusic::CMenuMusic() {
    design.Load("data/menu/musicroom/musicroom.dat");
    design.Find(list, 100);
    list->visible = true;
    guide.Load(21);
    guide.visible = true;
    files.Refresh();
    count = files.Count();
    rows = (count + 1) / kColumns;
    if (count) {
        const CInputManager* controller = g_MenuController;
        int items = rows;
        grid.horizontal.Bind(controller, MenuCursor::kHorizontal, kColumns, kColumns);
        grid.vertical.Bind(controller, MenuCursor::kVertical, items, kVisibleRows);
    }
}

CMenuMusic::~CMenuMusic() {
    files.Clear();
    design.Clear();
}
