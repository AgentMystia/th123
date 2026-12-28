#include "input/profile.h"
#include "input/font.h"

void PlayerProfile::CreateNameTexture(unsigned char red, unsigned char green, unsigned char blue) {
    CFont font;
    // Lower the font size by one for each extra pair of bytes and keep the baseline.
    int shrink = max(0, (static_cast<int>(display_name.size()) - 16) / 2 + 1);
    FontStyle style;
    strcpy_s(style.face, sizeof(style.face), "ＭＳ ゴシック");
    style.weight = FW_LIGHT;
    style.height = 14 - shrink;
    style.red_top = 255;
    style.green_top = 255;
    style.blue_top = 255;
    style.red_bottom = red;
    style.green_bottom = green;
    style.blue_bottom = blue;
    style.margin_x = 0;
    style.margin_y = shrink;
    style.spacing = 0;
    style.line_spacing = 2;
    style.outline = true;
    font.SetStyle(style);

    g_TextureManager.Release(name_texture);
    name_texture = g_TextureManager.CreateText(display_name.c_str(), &font, 256, 64, 0, 0);
    name_sprite.SetTexture(name_texture, 0, 0, 256, 32);
}
