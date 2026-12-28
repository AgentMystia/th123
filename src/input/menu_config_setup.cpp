#include "input/menu_config.h"
#include "io/game_config.h"
#include "graphics/design_lookup.h"

CMenuConfig::CMenuConfig() {
    config = GetGameConfig();
    design.Load("data/menu/config/config.dat");
    row_cursor.Bind(g_MenuController, MenuCursor::kVertical, kRowCount);
    for (int i = 0; i < kRowCount; ++i) {
        design.Find(rows[i], 100 + i);
        rows[i]->visible = true;
    }
    for (int i = 0; i < kDifficulties; ++i) {
        design.Find(difficulties[i], 200 + i);
        difficulties[i]->visible = true;
    }
    for (int i = 0; i < 2; ++i) {
        design.Find(display_modes[i], 500 + i);
        display_modes[i]->visible = true;
    }
    for (int i = 0; i < 2; ++i) {
        design.Find(frame_skips[i], 600 + i);
        frame_skips[i]->visible = true;
    }
    for (int i = 0; i < 2; ++i) {
        design.Find(fps_modes[i], 700 + i);
        fps_modes[i]->visible = true;
    }
    for (int i = 0; i < kSaveChoices; ++i) {
        design.Find(replay_modes[i], 800 + i);
        replay_modes[i]->visible = true;
    }
    FindElement(design, tracks[0], 300);
    tracks[0]->visible = true;
    FindElement(design, tracks[1], 400);
    tracks[1]->visible = true;

    meter_texture = g_TextureManager.Load("data/menu/config/mater.bmp", &width, &height);
    SetMeter(0, config->music_volume);
    SetMeter(1, config->sound_volume);
    guide.Load(20);
    guide.visible = true;
    unknown_b0 = false;
    value_cursor.Bind(g_MenuController, MenuCursor::kHorizontal, kDifficulties);
    value_cursor.index = max(0, min(kDifficulties - 1, config->difficulty));
}

CMenuConfig::~CMenuConfig() {
    g_TextureManager.Release(meter_texture);
    design.Clear();
}
