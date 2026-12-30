#pragma once

#include "core/resource_key.h"
#include "input/menu_music.h"
#include "input/profile_menu.h"

bool __fastcall TextResource::Open(const char* path) {
    assert(!strcmp(path, standalone ? "data/csv/system/music_limit.csv"
                                   : "data/csv/system/music.csv"));
    std::string table;
    for (int i = 0; i < (standalone ? 3 : 34); ++i) {
        char line[64];
        wsprintfA(line, "fixture-%d,Label%d\n", i, i);
        table += line;
    }
    size = table.size();
    text = new char[size + 1];
    memcpy(text, table.c_str(), size + 1);
    return true;
}

static void CheckMusicDraw(CMenuMusic& menu, int expected) {
    AttachDevice();
    g_Log.draw_count = 0;
    drawing_music = &menu;
    music_labels = 0;
    menu.Draw();
    drawing_music = NULL;
    assert(music_labels == expected);
}

static void TestMusicMenu() {
    std::set<unsigned> saved_tracks;
    GameProgress& progress = *GetGameProgress();
    saved_tracks.swap(progress.heard_tracks);
    progress.heard_tracks.insert(ResourceKey("FIXTURE-2"));
    assert(progress.HasHeardTrack("fixture-2") && !progress.HasHeardTrack("fixture-0"));
    InputCounters& held = g_MenuController->held;
    g_MenuController->Clear();
    standalone = true;
    {
        CMenuMusic menu;
        assert(menu.guide.visible && menu.list->visible && menu.count == 3 && menu.rows == 2);
        assert(menu.files.paths[2] == "fixture-2" && menu.files.names[2] == "Label2");
        assert(menu.files.names[0].find("<color 808080>") == 0);
        assert(menu.grid.horizontal.visible == 2 && menu.grid.vertical.visible == 16);
        held.buttons[0] = 1;
        assert(menu.Update() && !music_requests && menu.guide.alpha == 15);
        held.horizontal = 1;
        assert(menu.Update() && music_requests == 1 && last_cue == kMenuMove);
        g_MenuController->Clear();
        held.vertical = 1;
        assert(menu.Update() && menu.grid.vertical.index == 1 && !menu.grid.horizontal.index);
        g_MenuController->Clear();
        CheckMusicDraw(menu, 3);

        held.buttons[2] = 1;
        assert(menu.Update() && g_Menus.size() == 1 && last_cue == kMenuConfirm);
        assert(dynamic_cast<CProfileMenu*>(g_Menus.back()));
        PopMenu();
        g_MenuController->Clear();
        int tracks = title_tracks;
        held.buttons[1] = 1;
        assert(!menu.Update() && last_cue == kMenuCancel && title_tracks == tracks + 1);
        g_MenuController->Clear();
    }
    standalone = false;
    {
        CMenuMusic menu;
        assert(menu.count == 34 && menu.rows == 17);
        held.vertical = -1;
        held.horizontal = 1;
        assert(menu.Update() && menu.grid.vertical.index == 16 && menu.grid.horizontal.index == 1);
        assert(menu.grid.vertical.first == 1);
        g_MenuController->Clear();
        CheckMusicDraw(menu, 32);
        SetKeyHeld(DIK_ESCAPE, 1);
        assert(!menu.Update() && last_cue == kMenuCancel);
        SetKeyHeld(DIK_ESCAPE, 0);
        menu.files.Clear();
        assert(!menu.Update());
        CheckMusicDraw(menu, 0);
    }
    standalone = true;
    saved_tracks.swap(progress.heard_tracks);
}
