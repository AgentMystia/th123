#include "input/opening_script.h"

static inline void ScaleSprite(CSpriteEx& sprite, float x, float y, float z) {
    sprite.ScaleX(x);
    sprite.ScaleY(y);
    sprite.ScaleZ(z);
}

void OpeningLayer::Draw() {
    if (!alpha) {
        return;
    }

    CSpriteEx& sprite = sprites[frame % sprites.size()];
    sprite.ResetTransform();
    sprite.SetColor(D3DCOLOR_ARGB(alpha, red, green, blue));
    sprite.SetUV(u, v);
    ScaleSprite(sprite, scale_x, scale_y, 1);
    sprite.Rotate(0, 0, angle, 0, 0, 0);
    sprite.Translate(x, y, 0);
    g_Renderer.SetBlendMode(blend);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSU, address_u);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSV, address_v);
    sprite.Draw();
}

void OpeningScript::Draw() {
    g_Renderer.SetFilterMode(kFilterLinear);
    g_Renderer.SetBlendMode(kBlendAlpha);
    for (Layers::iterator it = layers.begin(); it != layers.end(); ++it) {
        it->Draw();
    }
    g_Renderer.SetFilterMode(kFilterPoint);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
    g_Renderer.SetBlendMode(kBlendAlpha);
}
