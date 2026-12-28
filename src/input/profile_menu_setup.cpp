#include "input/profile_menu.h"
#include "input/menu_assets.h"
#include "io/profiles.h"

CProfileMenu::CProfileMenu() {
    field.Bind(&g_DialogFont, 24);
    design.Load("data/profile/profile.dat");
    cursor.Bind(g_MenuController, MenuCursor::kVertical, kCommandCount);
    design.Find(name_box, 20);
    for (int i = 0; i < kCommandCount; ++i) {
        design.Find(commands[i], 100 + i);
        commands[i]->visible = true;
    }
    OpenProfileList();
    guides[0].Load(8);
    guides[1].Load(9);
    guides[2].Load(10);
    guides[3].Load(2);
    guides[4].Load(11);
    state = kCommands;
}

CProfileMenu::~CProfileMenu() {
    design.Clear();
    field.Release();
    profile.ReleaseNameTexture();
    ReloadPlayerProfiles();
}
