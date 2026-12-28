#include "input/menu_replay.h"

CMenuReplay::CMenuReplay() {
    FontStyle style;
    strcpy_s(style.face, sizeof(style.face), "ＭＳ ゴシック");
    style.height = 14;
    style.weight = FW_LIGHT;
    style.red_top = 255;
    style.green_top = 255;
    style.blue_top = 255;
    style.red_bottom = 160;
    style.green_bottom = 160;
    style.blue_bottom = 255;
    style.spacing = 0;
    style.line_spacing = 2;
    style.outline = true;
    font.SetStyle(style);

    g_RequestedMenu = kNoMenu;
    g_ActiveMenu = 3;
    design.Load("data/menu/replay/replay.dat");
    for (int i = 0; i < kCommandCount; ++i) {
        design.Find(commands[i], 100 + i);
        commands[i]->visible = true;
    }
    command_cursor.Bind(g_MenuController, MenuCursor::kVertical, kCommandCount);
    file_cursor.index = 0;
    Refresh();
    state = kChooseCommand;
    guides[0].Load(5);
    guides[1].Load(11);
    unsigned w, h;
    seat_texture = g_TextureManager.Load("data/menu/replay/replay_list_seat.bmp", &w, &h);
    seat.SetTexture(seat_texture, 0, 0, w, h);
}

CMenuReplay::~CMenuReplay() {
    g_TextureManager.Release(path_texture);
    g_TextureManager.Release(seat_texture);
    files.Clear();
    design.Clear();
}
