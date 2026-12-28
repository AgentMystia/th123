#include "input/menu_config.h"
#include "io/game_config.h"
#include "input/controls.h"
#include "input/direct_input.h"
#include "core/sound.h"
#include "io/profiles.h"
#include "io/system.h"
#include "graphics/device.h"
#include "sound/settings.h"

void CMenuConfig::Draw() {
    DrawMenuCursor(rows[row_cursor.index]->position.x, rows[row_cursor.index]->position.y + 5.0,
                   200.0f);
    design.Draw();
    meters[0].Draw(tracks[0]->position.x + 4.0, tracks[0]->position.y);
    meters[1].Draw(tracks[1]->position.x + 4.0, tracks[1]->position.y);
    guide.Draw();
}

void CMenuConfig::BindValue(int row) {
    switch (row) {
    case kDifficulty:
        value_cursor.BindHorizontal(g_MenuController, kDifficulties);
        value_cursor.index = max(0, min(kDifficulties - 1, config->difficulty));
        break;
    case kMusicVolume:
        value_cursor.BindHorizontal(g_MenuController, kVolumeSteps);
        value_cursor.index = max(0, min(kVolumeSteps - 1, config->music_volume / kVolumeStep));
        SetMeter(0, config->music_volume);
        break;
    case kSoundVolume:
        value_cursor.BindHorizontal(g_MenuController, kVolumeSteps);
        value_cursor.index = max(0, min(kVolumeSteps - 1, config->sound_volume / kVolumeStep));
        SetMeter(1, config->sound_volume);
        break;
    case kFullscreen:
        value_cursor.BindHorizontal(g_MenuController, 2);
        value_cursor.index = config->fullscreen;
        break;
    case kFrameSkip:
        value_cursor.BindHorizontal(g_MenuController, 2);
        value_cursor.index = config->frame_skip;
        break;
    case kShowFps:
        value_cursor.BindHorizontal(g_MenuController, 2);
        value_cursor.index = config->show_fps;
        break;
    case kReplaySave:
        value_cursor.BindHorizontal(g_MenuController, kSaveChoices);
        value_cursor.index = config->replay_save_mode;
        break;
    }
}

bool CMenuConfig::Update() {
    guide.Update();
    const InputCounters& held = g_MenuController->held;
    if (row_cursor.Update()) {
        PlaySystemSound(kMenuMove);
        BindValue(row_cursor.index);
    } else if (value_cursor.Update() && !held.vertical) {
        PlaySystemSound(kMenuMove);
        switch (row_cursor.index) {
        case kDifficulty:
            config->difficulty = value_cursor.index;
            break;
        case kMusicVolume:
            config->music_volume = value_cursor.index * kVolumeStep;
            SetTrackVolume(config->music_volume);
            SetMeter(0, config->music_volume);
            break;
        case kSoundVolume:
            config->sound_volume = value_cursor.index * kVolumeStep;
            SetSoundVolume(config->sound_volume);
            SetMeter(1, config->sound_volume);
            break;
        case kFullscreen:
            config->fullscreen = !config->fullscreen;
            SendMessageA(g_System.window, WM_SYSKEYDOWN, VK_RETURN, 0);
            break;
        case kFrameSkip:
            config->frame_skip = static_cast<signed char>(value_cursor.index);
            break;
        case kShowFps:
            config->show_fps = !config->show_fps;
            break;
        case kReplaySave:
            config->replay_save_mode = static_cast<signed char>(value_cursor.index);
            break;
        }
    } else if (held.buttons[0] == 1 && row_cursor.index == kBack) {
        PlaySystemSound(kMenuConfirm);
        SavePlayerSelection();
        return false;
    } else if (held.buttons[1] == 1 || KeyPressed(DIK_ESCAPE)) {
        PlaySystemSound(kMenuCancel);
        SavePlayerSelection();
        return false;
    }

    const unsigned selected = 0xffffffff;
    const unsigned normal = 0xff808080;
    for (int i = 0; i < kDifficulties; ++i) {
        difficulties[i]->SetColor(config->difficulty == i ? selected : normal);
    }
    config->fullscreen = !g_GraphicsDevice.presentation.Windowed;
    display_modes[0]->SetColor(!config->fullscreen ? selected : normal);
    display_modes[1]->SetColor(config->fullscreen ? selected : normal);
    frame_skips[0]->SetColor(config->frame_skip == 0 ? selected : normal);
    frame_skips[1]->SetColor(config->frame_skip == 1 ? selected : normal);
    fps_modes[0]->SetColor(config->show_fps ? selected : normal);
    fps_modes[1]->SetColor(!config->show_fps ? selected : normal);
    for (int i = 0; i < kSaveChoices; ++i) {
        replay_modes[i]->SetColor(config->replay_save_mode == i ? selected : normal);
    }
    return true;
}
