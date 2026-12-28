#pragma once

#include "input/menu_config.h"
#include "io/game_config.h"
#include "io/system.h"
#include "sound/settings.h"

static int track_percent = -1;
static int sound_percent = -1;

void SetTrackVolume(int percent) {
    assert(percent == g_Config.music_volume);
    track_percent = percent;
}

void SetSoundVolume(int percent) {
    assert(percent == g_Config.sound_volume);
    sound_percent = percent;
}

static void TestConfigColors(CMenuConfig& menu) {
    const unsigned normal = 0xff808080;
    const unsigned selected = 0xffffffff;
    for (int i = 0; i < CMenuConfig::kDifficulties; ++i) {
        assert(menu.difficulties[i]->sprite.vertices[0].color ==
               (i == g_Config.difficulty ? selected : normal));
    }
    for (int i = 0; i < CMenuConfig::kSaveChoices; ++i) {
        assert(menu.replay_modes[i]->sprite.vertices[0].color ==
               (i == g_Config.replay_save_mode ? selected : normal));
    }
    assert(menu.display_modes[g_Config.fullscreen]->sprite.vertices[0].color == selected);
    assert(menu.frame_skips[g_Config.frame_skip]->sprite.vertices[0].color == selected);
    assert(menu.fps_modes[!g_Config.show_fps]->sprite.vertices[0].color == selected);
}

static void TestConfigMenu() {
    g_MenuController->Clear();
    InputCounters& held = g_MenuController->held;
    int saves = selection_saves;
    g_Config.difficulty = 8;
    g_Config.music_volume = 54;
    g_Config.sound_volume = 100;
    g_Config.replay_save_mode = 4;
    g_Config.frame_skip = 0;
    g_Config.show_fps = false;
    g_Config.fullscreen = false;
    g_GraphicsDevice.presentation.Windowed = TRUE;

    unsigned meter;
    {
        CMenuConfig menu;
        meter = menu.meter_texture;
        assert(menu.config == &g_Config && menu.row_cursor.count == 8 && !menu.row_cursor.index);
        assert(menu.value_cursor.index == 3 && menu.value_cursor.count == 4);
        assert(menu.meters[0].width == 345 && menu.meters[1].width == 640);
        assert(menu.guide.visible && !menu.guide.alpha && textures[meter].live);

        held.horizontal = 1;
        assert(menu.Update() && last_cue == kMenuMove && g_Config.difficulty == 0);
        assert(menu.guide.alpha == 15);
        TestConfigColors(menu);

        // Changing rows takes precedence over changing the value.
        held.vertical = 1;
        assert(menu.Update() && menu.row_cursor.index == CMenuConfig::kMusicVolume);
        assert(menu.value_cursor.index == 10 && menu.value_cursor.count == 21);
        assert(track_percent == -1 && g_Config.music_volume == 54);
        held.vertical = 0;
        assert(menu.Update() && track_percent == 55 && menu.meters[0].width == 352);
        held.vertical = 1;
        assert(menu.Update() && menu.value_cursor.index == 20);
        held.vertical = 0;
        assert(menu.Update() && sound_percent == 0 && menu.meters[1].width == 0);

        // The game polls the actual presentation mode again after a toggle request.
        held.vertical = 1;
        assert(menu.Update() && menu.row_cursor.index == CMenuConfig::kFullscreen);
        held.vertical = 0;
        assert(!g_System.window);
        assert(menu.Update() && !g_Config.fullscreen && menu.value_cursor.index == 1);
        g_GraphicsDevice.presentation.Windowed = FALSE;
        held.horizontal = 0;
        assert(menu.Update() && g_Config.fullscreen);
        for (int row = CMenuConfig::kFrameSkip; row <= CMenuConfig::kReplaySave; ++row) {
            held.vertical = 1;
            assert(menu.Update() && menu.row_cursor.index == row);
            held.vertical = 0;
            held.horizontal = 1;
            assert(menu.Update());
            TestConfigColors(menu);
        }
        assert(g_Config.frame_skip == 1 && g_Config.show_fps && g_Config.replay_save_mode == 0);
        held.horizontal = 0;
        held.buttons[0] = 1;
        assert(menu.Update() && selection_saves == saves);

        // The synthetic layout has anchors but no background textures.
        AttachDevice();
        menu.design.cursor = menu.design.objects.end();
        g_Log.draw_count = 0;
        menu.Draw();
        assert(DrawsForTexture(meter) == 2);
        const DrawCall& music = FindDraw(meter);
        assert(music.vertices[0].x == 13.5f && music.vertices[0].y == 19.5f);
        assert(music.vertices[1].x == 365.5f && g_Renderer.state.filter == kFilterPoint);

        held.vertical = 1;
        assert(menu.Update() && menu.row_cursor.index == CMenuConfig::kBack);
        held.vertical = 0;
        assert(!menu.Update() && last_cue == kMenuConfirm && selection_saves == saves + 1);
    }
    assert(!textures[meter].live);
    g_MenuController->Clear();
    CMenuConfig canceled;
    SetKeyHeld(DIK_ESCAPE, 1);
    assert(!canceled.Update() && last_cue == kMenuCancel && selection_saves == saves + 2);
    SetKeyHeld(DIK_ESCAPE, 0);
}
