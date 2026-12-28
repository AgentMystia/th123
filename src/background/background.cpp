#include "background/background.h"
#include "background/stage_util.h"
#include "graphics/renderer.h"

BackgroundBase::BackgroundBase() {
    offset.x = offset.y = opacity = tint.x = tint.y = tint.z = 0;
}

BackgroundBase::~BackgroundBase() {
    for (unsigned int i = 0; i < detail_textures.size(); ++i) {
        g_TextureManager.Release(detail_textures[i]);
    }
    for (unsigned int i = 0; i < tile_textures.size(); ++i) {
        g_TextureManager.Release(tile_textures[i]);
    }
}

void BackgroundBase::DrawTiles() {
    g_Renderer.SetBlendMode(kBlendAlpha);
    g_Renderer.SetFilterMode(kFilterPoint);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);

    for (int i = 0; i < kTileCount; ++i) {
        if (!tile_textures[i]) {
            continue;
        }
        CEffectSprite& sprite = tiles[i];
        sprite.ResetTransform();
        sprite.Translate(offset.x, offset.y, 0);
        g_Camera.Apply(sprite, 1, 1);
        // Camera translation and scale preserve the top-left and bottom-right corners.
        if (sprite.transformed[3].x < 0 || sprite.transformed[0].x > 640
            || sprite.transformed[3].y < 0 || sprite.transformed[0].y > 480.0) {
            continue;
        }
        sprite.DrawColor(tint.x, tint.y, tint.z);
    }

    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
}

static __forceinline void FadeSprites(std::vector<CEffectSprite>& sprites, const float& opacity) {
    for (unsigned int i = 0, count = sprites.size(); i < count; ++i) {
        unsigned int alpha = static_cast<unsigned int>(opacity * 255.0);
        sprites[i].SetColor((alpha << 24) | 0xffffff);
    }
}

void BackgroundBase::SetFade(FadeState state, float step) {
    fade = state;
    switch (state) {
    case kAppearing:
        opacity_step = step;
        break;
    case kVisible:
        opacity = 1;
        break;
    case kDisappearing:
        opacity_step = step;
        break;
    case kHidden:
        opacity = 0;
        break;
    }
    FadeSprites(details, opacity);
    FadeSprites(tiles, opacity);
}

void BackgroundBase::UpdateFade() {
    switch (fade) {
    case kAppearing:
        opacity += opacity_step;
        if (opacity >= 1.0f) {
            opacity = 1.0f;
            fade = kVisible;
        }
        FadeSprites(details, opacity);
        FadeSprites(tiles, opacity);
        break;

    case kDisappearing:
        opacity += opacity_step;
        if (opacity <= 0) {
            opacity = 0;
            fade = kHidden;
        }
        FadeSprites(details, opacity);
        FadeSprites(tiles, opacity);
        break;
    }
}

BGCommon::BGCommon(int stage, int y_offset, int layout) {
    LoadTiles(stage, y_offset, layout);
}

void BGCommon::DrawBack() {
    DrawTiles();
}

void BGCommon::TransformShadow(CEffectSprite& sprite) {
    ProjectShadow(sprite, 0x80000000);
}
