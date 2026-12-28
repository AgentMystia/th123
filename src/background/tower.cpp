#include "background/stages.h"
#include "background/stage_util.h"
#include "graphics/renderer.h"

BG33::BG33() {
    tile_textures.assign(24, TextureHandle());
    tiles.assign(24, CEffectSprite());
    char path[MAX_PATH];
    for (int i = 0; i < 24; ++i) {
        int x = (i % kTileColumns) * 256;
        int y = (i / kTileColumns) * 256;
        wsprintfA(path, "data/background/BG33/0000[%02d][%02d].bmp",
                  i / kTileColumns + 1, i % kTileColumns + 1);
        tile_textures[i] = g_TextureManager.Load(path, 0, 0);
        if (tile_textures[i]) {
            tiles[i].SetTexture(tile_textures[i], 0, 0, 256, 256, 700 - x, 860 - y);
        }
    }
    PrepareDetails(*this, 2);
    unsigned int width, height;
    wsprintfA(path, "data/background/BG33/0001.bmp");
    LoadDetail(*this, 0, path, width, height, 700, 228);
    wsprintfA(path, "data/background/BG33/0002.bmp");
    LoadDetail(*this, 1, path, width, height, 350, 152);
    frame = 0;
}

void BG33::Update() {
    frame = (frame + 1) & 1023;
}

void BG33::TransformShadow(CEffectSprite& sprite) {
    ProjectShadow(sprite, 0x80000000);
}

void BG33::DrawBack() {
    g_Renderer.SetBlendMode(kBlendAlpha);
    g_Renderer.SetFilterMode(kFilterPoint);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    // Draw a fifth row while the four-row background wraps vertically.
    for (int i = 0; i < kTileCount; ++i) {
        int index = i + (frame / 256) * kTileColumns;
        int y = -frame;
        if (index >= 24) {
            y += 1024;
            index %= 24;
        }
        CEffectSprite& sprite = tiles[index];
        sprite.ResetTransform();
        sprite.Translate(offset.x, offset.y + y, 0);
        g_Camera.Apply(sprite, 1, 1);
        if (sprite.transformed[3].x < 0 || sprite.transformed[0].x > 640
            || sprite.transformed[3].y < 0 || sprite.transformed[0].y > 480.0) {
            continue;
        }
        sprite.DrawColor(tint.x, tint.y, tint.z);
    }

    g_Renderer.SetBlendMode(kBlendAdd);
    DrawGlow(*this);
    g_Renderer.SetBlendMode(kBlendAlpha);
    details[0].ResetTransform();
    g_Camera.Apply(details[0], 1, 1);
    details[0].DrawColor(tint.x, tint.y, tint.z);
    g_Renderer.SetBlendMode(kBlendAlpha);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
}
