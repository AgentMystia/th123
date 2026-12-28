#include "input/profile_select.h"
#include "input/input_manager.h"

CMenuSelect::CMenuSelect() {
    g_RequestedMenu = 3;
    design.Load("data/menu/select/select.dat");
    cursor.Bind(g_MenuController, MenuCursor::kVertical, kCommandCount);
    for (int i = 0; i < kCommandCount; ++i) {
        design.Find(commands[i], 100 + i * 10);
        commands[i]->visible = true;
    }
    OpenProfileList();
    state = kCommands;
    guides[0].Load(5);
    guides[1].Load(11);
    g_RequestedMenu = kNoMenu;
}

CMenuSelect::~CMenuSelect() {
    design.Clear();
}

void OpenMenu(Menu* menu) {
    PushMenu(menu);
}
