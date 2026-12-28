#include "framework/application.h"
#include "framework/asset_mode.h"

AssetMode g_AssetMode;

ApplicationSettings::ApplicationSettings() {
    window = 0;
    instance = 0;
    width = 0;
    height = 0;
    show_cursor = true;
    graphics = true;
    input = true;
    sound = true;
    ime = false;
    threaded_drawing = false;
    show_fps = false;
    use_converted_assets = false;
    sound_flags = 0;
    first_scene = 0;
    manager = 0;
    fade = 0;
}
