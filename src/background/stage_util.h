#pragma once

#include "background/background.h"

static __forceinline void ScaleSprite(CEffectSprite& sprite, float x, float y, float z) {
    sprite.ScaleX(x);
    sprite.ScaleY(y);
    sprite.ScaleZ(z);
}

static __forceinline void ProjectShadow(CEffectSprite& sprite, unsigned long color) {
    ScaleSprite(sprite, 1, 0.3f, 1);
    sprite.Rotate(160, 0, 0, 0, 0, 0);
    sprite.SetColor(color);
}

static __forceinline void PrepareDetails(BackgroundBase& layer, unsigned int count) {
    layer.detail_textures.assign(count, TextureHandle());
    layer.details.assign(count, CEffectSprite());
}

static __forceinline void LoadDetail(BackgroundBase& layer, int index, const char* path,
                                     unsigned int& width, unsigned int& height, int x, int y) {
    layer.detail_textures[index] = g_TextureManager.Load(path, &width, &height);
    layer.details[index].SetTexture(layer.detail_textures[index], 0, 0, width, height, x, y);
}

static __forceinline void LoadBottomCentered(BackgroundBase& layer, int index, const char* path,
                                             unsigned int& width, unsigned int& height) {
    layer.detail_textures[index] = g_TextureManager.Load(path, &width, &height);
    layer.details[index].SetTexture(layer.detail_textures[index], 0, 0, width, height,
                                    width / 2, height);
}

static __forceinline void SetFullTexture(CEffectSprite& sprite, TextureHandle texture,
                                         int width, int height) {
    sprite.SetTexture(texture, 0, 0, width, height, 0, 0);
}

static __forceinline void DrawRotor(BackgroundBase& layer, int index, const int& frame) {
    layer.details[index].ResetTransform();
    layer.details[index].Rotate(0, float((frame + index * 45) * 2), 0, 0, 0, 0);
    layer.details[index].Rotate(0, 0, -8, 0, 0, 0);
    layer.details[index].Translate(492, -401, 0);
    layer.details[index].Translate(layer.offset.x, layer.offset.y, 0);
    g_Camera.Apply(layer.details[index], 1, 1);
    layer.details[index].DrawColor(layer.tint.x, layer.tint.y, layer.tint.z);
}

// BG33 and BG34 use the second detail twice to form a symmetrical glow.
static __forceinline void DrawGlow(BackgroundBase& layer) {
    layer.details[1].ResetTransform();
    ScaleSprite(layer.details[1], 2, 2, 1);
    g_Camera.Apply(layer.details[1], 1, 1);
    layer.details[1].DrawColor(layer.tint.x, layer.tint.y, layer.tint.z);
    layer.details[1].ResetTransform();
    ScaleSprite(layer.details[1], -2, 2, 1);
    g_Camera.Apply(layer.details[1], 1, 1);
    layer.details[1].DrawColor(layer.tint.x, layer.tint.y, layer.tint.z);
}
