#include "background/stages.h"
#include "graphics/renderer.h"
#include "background/stage_util.h"

static __forceinline void DrawSky(BackgroundBase& layer, int horizon, bool ground) {
    layer.tiles[horizon].ResetTransform();
    layer.tiles[horizon].Translate(layer.offset.x, layer.offset.y, 0);
    g_Camera.Apply(layer.tiles[horizon], 1, 1);
    // The last tile in the selected row supplies the moving horizon.
    int r = min(255, max(0, 126 - int(layer.tint.x * -255.0)));
    int g = min(255, max(0, 206 - int(layer.tint.y * -255.0)));
    int b = min(255, max(0, 244 - int(layer.tint.z * -255.0)));
    g_Renderer.DrawRect(0, 0, 640, layer.tiles[horizon].transformed[3].y,
                        0xff000000 | (r << 16) | (g << 8) | b, true);
    if (ground) {
        r = min(255, max(0, 204 - int(layer.tint.x * -255.0)));
        g = min(255, max(0, 225 - int(layer.tint.y * -255.0)));
        b = min(255, max(0, 152 - int(layer.tint.z * -255.0)));
        g_Renderer.DrawRect(0, layer.tiles[horizon].transformed[3].y, 640, 480,
                            0xff000000 | (r << 16) | (g << 8) | b, true);
    }
}

static __forceinline void DrawClouds(BackgroundBase& layer, int base, const CloudOffsets& clouds) {
    g_Renderer.SetFilterMode(kFilterLinear);
    layer.details[base].ResetTransform();
    layer.details[base].Translate(clouds.large_x, -750, 0);
    layer.details[base].Translate(layer.offset.x, layer.offset.y, 0);
    g_Camera.Apply(layer.details[base], 1, 1);
    layer.details[base].DrawColor(layer.tint.x, layer.tint.y, layer.tint.z);
    layer.details[base + 1].ResetTransform();
    layer.details[base + 1].Translate(clouds.small_x, -320, 0);
    layer.details[base + 1].Translate(layer.offset.x, layer.offset.y, 0);
    g_Camera.Apply(layer.details[base + 1], 1, 1);
    layer.details[base + 1].DrawColor(layer.tint.x, layer.tint.y, layer.tint.z);
    g_Renderer.SetFilterMode(kFilterPoint);
}

template<class Stage>
static __forceinline void AdvanceClouds(Stage& layer, bool count_frames) {
    if (count_frames) {
        ++layer.frame;
    }
    layer.clouds.large_x -= 1.5;
    if (layer.clouds.large_x < -1200) {
        layer.clouds.large_x = 800;
    }
    layer.clouds.small_x -= 1.0;
    if (layer.clouds.small_x < -800) {
        layer.clouds.small_x = 800;
    }
}

BG36::BG36() {
    LoadTiles(36, 86, 1);
    PrepareDetails(*this, 4);
    unsigned int width, height;
    LoadBottomCentered(*this, 0, "data/background/BG36/tori1.bmp", width, height);
    LoadBottomCentered(*this, 1, "data/background/BG36/tori2.bmp", width, height);
    detail_textures[2] = g_TextureManager.Load("data/background/BG36/clowd_l.bmp", &width, &height);
    SetFullTexture(details[2], detail_textures[2], width, height);
    LoadBottomCentered(*this, 3, "data/background/BG36/clowd_s.bmp", width, height);
    frame = 0;
    clouds.large_x = -400;
    clouds.small_x = -300;
}

void BG36::Update() {
    AdvanceClouds(*this, true);
}

void BG36::DrawBack() {
    DrawSky(*this, 17, false);
    DrawClouds(*this, 2, clouds);
    DrawTiles();
    g_Renderer.SetFilterMode(kFilterLinear);
    for (int i = 0; i < 2; ++i) {
        DrawRotor(*this, i, frame);
    }
    g_Renderer.SetFilterMode(kFilterPoint);
}

void BG36::TransformShadow(CEffectSprite& sprite) {
    ProjectShadow(sprite, 0x80000000);
}

BG37::BG37() {
    LoadTiles(37, 86, 1);
    PrepareDetails(*this, 4);
    unsigned int width, height;
    LoadBottomCentered(*this, 0, "data/background/BG37/tori1.bmp", width, height);
    detail_textures[2] = g_TextureManager.Load("data/background/BG37/clowd_l.bmp", &width, &height);
    SetFullTexture(details[2], detail_textures[2], width, height);
    LoadBottomCentered(*this, 3, "data/background/BG37/clowd_s.bmp", width, height);
    frame = 0;
    clouds.large_x = -400;
    clouds.small_x = -300;
}

void BG37::Update() {
    AdvanceClouds(*this, true);
}

void BG37::DrawBack() {
    DrawSky(*this, 17, false);
    DrawClouds(*this, 2, clouds);
    DrawTiles();
    g_Renderer.SetFilterMode(kFilterLinear);
    DrawRotor(*this, 0, frame);
    g_Renderer.SetFilterMode(kFilterPoint);
}

void BG37::TransformShadow(CEffectSprite& sprite) {
    ProjectShadow(sprite, 0x80000000);
}

BG38::BG38() {
    LoadTiles(38, 86, 1);
    PrepareDetails(*this, 2);
    unsigned int width, height;
    detail_textures[0] = g_TextureManager.Load("data/background/BG38/clowd_l.bmp", &width, &height);
    SetFullTexture(details[0], detail_textures[0], width, height);
    LoadBottomCentered(*this, 1, "data/background/BG38/clowd_s.bmp", width, height);
    frame = 0;
    clouds.large_x = -400;
    clouds.small_x = -300;
}

void BG38::Update() {
    AdvanceClouds(*this, false);
}

void BG38::DrawBack() {
    DrawSky(*this, 23, true);
    DrawTiles();
    DrawClouds(*this, 0, clouds);
}

void BG38::TransformShadow(CEffectSprite& sprite) {
    ProjectShadow(sprite, 0x80000000);
}
