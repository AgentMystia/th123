#include "game/network_display.h"
#include "input/font.h"
#include "input/profile.h"

static __forceinline void CreateName(CNetworkBase& session, int side, CFont& font,
                                     FontStyle& style, std::string& text) {
    text = session.identity.names[side];
    // Count encoded bytes. The right label starts shrinking one byte earlier.
    int shrink = max(0, (static_cast<int>(text.size()) - (side ? 15 : 16)) / 2);
    style.height = 14 - shrink;
    style.red_top = 255;
    style.green_top = 255;
    style.blue_top = 255;
    style.red_bottom = side ? 255 : 160;
    style.green_bottom = side ? 128 : 160;
    style.blue_bottom = side ? 128 : 255;
    style.margin_x = 0;
    style.margin_y = shrink / 2;
    font.SetStyle(style);
    session.name_textures[side] = g_TextureManager.CreateText(text.c_str(), &font, 128, 32, 0, 0);
    // Only the upper half of the left texture is displayed.
    session.name_sprites[side].SetTexture(session.name_textures[side], 0, 0, 128, side ? 32 : 16);
}

void CNetworkBase::CreateNameTextures() {
    CFont font;
    FontStyle style;
    std::string text;
    strcpy_s(style.face, sizeof(style.face), "ＭＳ ゴシック");
    style.weight = FW_LIGHT;
    style.spacing = 0;
    style.line_spacing = 2;
    style.outline = true;

    CreateName(*this, 0, font, style, text);
    CreateName(*this, 1, font, style, text);
}

void CNetworkBase::BindInputs(CInputManager* manager, PlayerProfile* profile) {
    source_input = manager;
    selected_input = manager;
    local_player = &profile->controller;
    players[0].manager = &inputs[0].manager;
    players[1].manager = &inputs[1].manager;
    delay[0] = 1;
    delay[1] = 1;
    client_scene.scene = -1;
    server_scene.scene = -1;
    input_packet.scene = -1;
    unknown_6c0 = false;
    Reset();
    unknown_6c4 = -1;
    unknown_6cc = 0;
    replay_length = 0;
    CreateNameTextures();
}
