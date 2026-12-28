#include "input/profile_keys.h"
#include "input/profile.h"
#include "input/controls.h"

CProfileKeyConfig::CProfileKeyConfig(PlayerProfile* owner, int index) {
    profile = owner;
    player = index;
    signed char device = ActiveDevice();
    if (device == kKeyboardDevice) {
        bindings = profile->keyboard;
    } else {
        bindings = profile->gamepad;
        bindings.device = device;
    }
    control_option = profile->controller.control_option;

    held = 1;
    slot = 0;
    design.Load("data/profile/keyconfig/keyconfig.dat");
    design.Find(title, 100);
    design.Find(anchor, 103);
    title->visible = true;
    anchor->visible = true;
    design.Find(choices[0], 120);
    design.Find(choices[1], 121);
    choices[0]->visible = true;
    choices[1]->visible = true;

    key_texture = g_TextureManager.Load("data/profile/keyconfig/010_KeyConfig_moji1.bmp", 0, 0);
    key_tiles.SetTexture(key_texture, 0, 0, 64, 16);
    pad_texture = g_TextureManager.Load("data/profile/keyconfig/011_KeyConfig_moji2.bmp", 0, 0);
    pad_tiles.SetTexture(pad_texture, 0, 0, 64, 16);
    UpdateChoices();
    profile->CreateNameTexture(160, 160, 255);
    guides[0].Load(16);
    guides[1].Load(17);
    guides[0].visible = true;
}
