#include "background/stages.h"
#include "background/stage_util.h"
#include "graphics/renderer.h"

#include <math.h>

BG34::BG34() {
    tile_textures.assign(kTileCount * 2, TextureHandle());
    tiles.assign(kTileCount * 2, CEffectSprite());
    char path[MAX_PATH];
    unknown_6c = 1200;
    for (int i = 0; i < kTileCount; ++i) {
        int x = (i % kTileColumns) * 256;
        int y = (i / kTileColumns) * 256;
        wsprintfA(path, "data/background/BG34/0000[%02d][%02d].bmp",
                  i / kTileColumns + 1, i % kTileColumns + 1);
        tile_textures[i] = g_TextureManager.Load(path, 0, 0);
        if (tile_textures[i]) {
            tiles[i].SetTexture(tile_textures[i], 0, 0, 256, 256, 700 - x, 2316 - y);
        }
        wsprintfA(path, "data/background/BG34/0001[%02d][%02d].bmp",
                  i / kTileColumns + 1, i % kTileColumns + 1);
        int index = i + kTileCount;
        tile_textures[index] = g_TextureManager.Load(path, 0, 0);
        if (tile_textures[index]) {
            tiles[index].SetTexture(tile_textures[index], 0, 0,
                                    256, 256, 700 - x, 1116 - y);
        }
    }

    PrepareDetails(*this, 34);
    unsigned int width, height;
    wsprintfA(path, "data/background/BG34/0001.bmp");
    LoadDetail(*this, 0, path, width, height, 700, 187);
    wsprintfA(path, "data/background/BG34/0002.bmp");
    LoadDetail(*this, 1, path, width, height, 350, 230);
    wsprintfA(path, "data/background/BG34/0003.bmp");
    LoadDetail(*this, 2, path, width, height, 350, 480);
    wsprintfA(path, "data/background/BG34/0004.bmp");
    detail_textures[3] = g_TextureManager.Load(path, &width, &height);
    details[3].SetTexture(detail_textures[3], 0, 0, width, height, width / 2, height / 2);
    for (int i = 0; i < 30; ++i) {
        wsprintfA(path, "data/background/BG34/object/objectFa%03d.bmp", i);
        detail_textures[i + 4] = g_TextureManager.Load(path, &width, &height);
        details[i + 4].SetTexture(detail_textures[i + 4], 0, 0,
                                  width, height, width / 2, height / 2 - 20);
    }
    frame = 0;
}

void BG34::Update() {
    ++frame;
}

void BG34::TransformShadow(CEffectSprite& sprite) {
    ScaleSprite(sprite, 1, 0.05f, 1);
    sprite.Rotate(0, 0, 0, 0, 0, 0);
    sprite.SetColor(0);
}

// Keep the initial ascent intact, then repeat the second 1200-pixel span.
static __forceinline float WrapY(const float& y) {
    return y > 1200 ? fmodf(y, 1200) + 1200.0 : y;
}

void BG34::DrawFront() {
    float y = WrapY(offset.y);
    details[3].ResetTransform();
    ScaleSprite(details[3], 20, 3, 1);
    details[3].Translate(0, y, 0.1f);
    g_Camera.Apply(details[3], 1, 1);
    g_Renderer.SetDepth(true, false);
    g_Renderer.SetDepthFunc(D3DCMP_GREATER);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    g_Renderer.SetFilterMode(kFilterLinear);
    g_Renderer.SetBlendMode(kBlendAdd);
    details[3].DrawColor(tint.x, tint.y, tint.z);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
    g_Renderer.SetFilterMode(kFilterPoint);
    g_Renderer.SetBlendMode(kBlendAlpha);
    g_Renderer.SetDepthFunc(D3DCMP_ALWAYS);
    g_Renderer.SetDepth(false, false);
}

static __forceinline bool DrawRows(BackgroundBase& layer, int count, float y) {
    for (int i = 0; i < count; ++i) {
        CEffectSprite& sprite = layer.tiles[i];
        sprite.ResetTransform();
        sprite.Translate(layer.offset.x, y, 0);
        g_Camera.Apply(sprite, 1, 1);
        if (sprite.transformed[3].x < 0 || sprite.transformed[0].x > 640) {
            continue;
        }
        if (sprite.transformed[3].y < 0) {
            i += BackgroundBase::kTileColumns - 1;
            continue;
        }
        if (sprite.transformed[0].y > 480.0) {
            return false;
        }
        sprite.DrawColor(layer.tint.x, layer.tint.y, layer.tint.z);
    }
    return true;
}

void BG34::DrawBack() {
    g_Renderer.SetBlendMode(kBlendAlpha);
    g_Renderer.SetFilterMode(kFilterPoint);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    float y = WrapY(offset.y);
    // The first sheet repeats one span above the stack. Once a row
    // begins below the viewport all lower rows can be skipped.
    if (DrawRows(*this, kTileCount, y - 1200.0)) {
        DrawRows(*this, 2 * kTileCount, y);
    }

    g_Renderer.SetFilterMode(kFilterLinear);
    g_Renderer.SetBlendMode(kBlendAlpha);
    details[2].ResetTransform();
    details[2].SetColor(0x80ffffff);
    ScaleSprite(details[2], 2, 2, 1);
    details[2].Translate(0, y, 0);
    g_Camera.Apply(details[2], 1, 1);
    details[2].DrawColor(tint.x, tint.y, tint.z);
    details[2].ResetTransform();
    details[2].SetColor(0x80ffffff);
    ScaleSprite(details[2], -2, 2, 1);
    details[2].Translate(0, y, 0);
    g_Camera.Apply(details[2], 1, 1);
    details[2].DrawColor(tint.x, tint.y, tint.z);

    g_Renderer.SetBlendMode(kBlendAdd);
    // Thirty frames, each displayed for two ticks.
    int index = frame % 60 / 2 + 4;
    details[index].ResetTransform();
    double lift = y / 100.0 > 10.0 ? 10.0 : y / 100.0;
    details[index].Translate(0, float(-lift), 0);
    ScaleSprite(details[index], 3, 3, 1);
    g_Camera.Apply(details[index], 1, 1);
    details[index].DrawColor(tint.x, tint.y, tint.z);
    g_Renderer.SetBlendMode(kBlendAdd);
    DrawGlow(*this);

    g_Renderer.SetFilterMode(kFilterPoint);
    g_Renderer.SetBlendMode(kBlendAlpha);
    int alpha;
    if (y < 50.0) {
        alpha = 255;
    } else if (y < 177) {
        alpha = int(255.0 - (y - 50.0) * 2);
    } else {
        alpha = 0;
    }
    details[0].ResetTransform();
    details[0].SetColor((unsigned(alpha) << 24) | 0xffffff);
    details[0].Translate(0, y, 0);
    g_Camera.Apply(details[0], 1, 1);
    details[0].DrawColor(tint.x, tint.y, tint.z);
    details[0].ResetTransform();
    details[0].SetColor((unsigned(alpha) << 24) | 0xffffff);
    ScaleSprite(details[0], -1, 1, 1);
    details[0].Translate(0, y, 0);
    g_Camera.Apply(details[0], 1, 1);
    details[0].DrawColor(tint.x, tint.y, tint.z);

    g_Renderer.SetBlendMode(kBlendAlpha);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
}
