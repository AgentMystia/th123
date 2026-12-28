#include "background/stages.h"
#include "background/stage_util.h"
#include "graphics/renderer.h"

BG02::BG02() {
    LoadTiles(2, 0, 0);
    PrepareDetails(*this, 48);
    for (int i = 0; i < 16; ++i) {
        char path[MAX_PATH];
        unsigned int width, height;
        wsprintfA(path, "data/background/BG02/left/a%02d.bmp", i);
        detail_textures[i * 3] = g_TextureManager.Load(path, &width, &height);
        SetFullTexture(details[i * 3], detail_textures[i * 3], width, height);
        wsprintfA(path, "data/background/BG02/center/b%02d.bmp", i);
        detail_textures[i * 3 + 1] = g_TextureManager.Load(path, &width, &height);
        SetFullTexture(details[i * 3 + 1], detail_textures[i * 3 + 1], width, height);
        wsprintfA(path, "data/background/BG02/right/c%02d.bmp", i);
        detail_textures[i * 3 + 2] = g_TextureManager.Load(path, &width, &height);
        SetFullTexture(details[i * 3 + 2], detail_textures[i * 3 + 2], width, height);
    }
    frame = 0;
}

void BG02::Update() {
    ++frame;
}

void BG02::TransformShadow(CEffectSprite& sprite) {
    ProjectShadow(sprite, 0x80000000);
}

template<int N>
static __forceinline void DrawStrip(BackgroundBase& layer, int index, float x, bool scroll) {
    layer.details[index + N].ResetTransform();
    ScaleSprite(layer.details[index + N], 2, 2, 1);
    layer.details[index + N].Translate(x, -472, 0);
    if (scroll) {
        layer.details[index + N].Translate(layer.offset.x, layer.offset.y, 0);
    }
    g_Camera.Apply(layer.details[index + N], 1, 1);
    layer.details[index + N].DrawColor(layer.tint.x, layer.tint.y, layer.tint.z);
}

void BG02::DrawBack() {
    DrawTiles();
    // Each of the sixteen triplets lasts six updates. Only the sides scroll.
    int index = frame / 6 % 16 * 3;
    g_Renderer.SetBlendMode(kBlendAdd);
    g_Renderer.SetFilterMode(kFilterLinear);
    DrawStrip<0>(*this, index, -332, true);
    DrawStrip<1>(*this, index, 54, false);
    DrawStrip<2>(*this, index, 312, true);
    g_Renderer.SetFilterMode(kFilterPoint);
    g_Renderer.SetBlendMode(kBlendAlpha);
}
