#include "input/menu_connect.h"
#include "input/file_list.h"
#include "input/menu_assets.h"
#include "io/game_config.h"
#include "game/mode.h"

CMenuConnect::CMenuConnect() {
    network = CurrentNetwork();
    digits_texture = g_TextureManager.CreateText(
        "０１２３４５６７８９<br>▲<br>　　　.　　　.　　　.　　　:",
        &g_DialogFont, 256, 256, NULL, NULL);
    digits.SetTexture(digits_texture, 0, 0, 256, 16);
    number.SetTexture(digits_texture, 1, 0, 15, 16, 10, 0.0f, 0, 0, false);
    number.Bind(&command_cursor.index);
    marker.SetTexture(digits_texture, 0, 16, 16, 16, 15, -13);
    separators.SetTexture(digits_texture, 0, 32, 256, 16);
    design.Load("data/menu/connect/connect.dat");
    for (int i = 0; i < kCommandCount; ++i) {
        design.Find(commands[i], 100 + i);
        commands[i]->visible = true;
    }
    command_cursor.Bind(g_MenuController, MenuCursor::kVertical, kCommandCount);
    HideDialog();
    state = kCommands;
    OpenProfileList();
    config = GetGameConfig();
    guides[0].Load(8);
    guides[1].Load(11);
    guides[2].Load(0);
    guides[3].Load(2);
    guides[4].Load(1);
    guides[5].Load(2);
    guides[6].Load(5);
    guides[7].Load(10);
    g_RequestedMenu = kNoMenu;
}

CMenuConnect::~CMenuConnect() {
    g_ProfileList.Clear();
    g_TextureManager.Release(digits_texture);
    g_TextureManager.Release(list_texture);
    design.Clear();
}
