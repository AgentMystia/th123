#include "background/stages.h"
#include "background/stage_util.h"
#include "core/math.h"
#include "graphics/renderer.h"

BG04::BG04() {
    LoadTiles(4, 0, 0);
    PrepareDetails(*this, 1);
    unsigned int width, height;
    detail_textures[0] = g_TextureManager.Load("data/background/BG04/cloud2.bmp", &width, &height);
    details[0].SetTexture(detail_textures[0], 0, 0, 640, 192, 320, 80);
    frame = 0;
}

void BG04::Update() {
    ++frame;
}

void BG04::DrawFront() {
    g_Renderer.SetBlendMode(kBlendAlpha);
    g_Renderer.SetFilterMode(kFilterLinear);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    details[0].ResetTransform();
    details[0].SetUV(frame * 0.25 - g_Camera.offset.x / 2.5, 0);
    ScaleSprite(details[0], 2.5f, 2.5f, 1);
    details[0].Translate(offset.x - g_Camera.offset.x, offset.y, 0);
    g_Camera.Apply(details[0], 1, 1);
    details[0].DrawColor(tint.x, tint.y, tint.z);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
    g_Renderer.SetFilterMode(kFilterPoint);
}

void BG04::DrawBack() {
    DrawTiles();
}

void BG04::TransformShadow(CEffectSprite& sprite) {
    ProjectShadow(sprite, 0x80000000);
}

BG12::BG12() {
    LoadTiles(12, 86, 0);
    PrepareDetails(*this, 2);
    unsigned int width, height;
    LoadBottomCentered(*this, 0, "data/background/BG12/tori1.bmp", width, height);
    LoadBottomCentered(*this, 1, "data/background/BG12/tori2.bmp", width, height);
    frame = 0;
}

void BG12::Update() {
    // Four weather IDs change the rotation speed of the two foreground quads.
    if (g_WeatherId == 14) {
        return;
    }
    ++frame;
    if (g_WeatherId == 10 || g_WeatherId == 11) {
        frame += 3;
    }
    if (g_WeatherId == 13) {
        frame += 10;
    }
}

void BG12::DrawBack() {
    DrawTiles();
    g_Renderer.SetFilterMode(kFilterLinear);
    for (int i = 0; i < 2; ++i) {
        DrawRotor(*this, i, frame);
    }
    g_Renderer.SetFilterMode(kFilterPoint);
}

void BG12::TransformShadow(CEffectSprite& sprite) {
    ProjectShadow(sprite, 0x80000000);
}

BG16::BG16() {
    LoadTiles(16, 0, 0);
    PrepareDetails(*this, 4);
    unsigned int width, height;
    LoadDetail(*this, 0, "data/background/BG16/0001.bmp", width, height, 128, 128);
    LoadDetail(*this, 1, "data/background/BG16/0002.bmp", width, height, 128, 128);
    LoadDetail(*this, 2, "data/background/BG16/0003.bmp", width, height, 0, 64);
    LoadDetail(*this, 3, "data/background/BG16/0004.bmp", width, height, 32, 32);
    frame = 0;
}

void BG16::Update() {
    ++frame;
}

void BG16::DrawMiddle() {
    g_Renderer.SetBlendMode(kBlendAdd);
    details[0].ResetTransform();
    details[0].Rotate(0, 0, frame / 5.0, 0, 0, 0);
    ScaleSprite(details[0], 3.5f, 0.21875f, 1);
    details[0].Translate(offset.x, offset.y, 0);
    g_Camera.Apply(details[0], 1, 1);
    details[0].Draw();

    details[1].ResetTransform();
    details[1].Rotate(0, 0, -float(frame) / 5.0, 0, 0, 0);
    ScaleSprite(details[1], 4, 0.25f, 1);
    details[1].Translate(offset.x, offset.y, 0);
    g_Camera.Apply(details[1], 1, 1);
    details[1].Draw();

    g_Renderer.SetFilterMode(kFilterLinear);
    // Four light sources, with a quarter-turn phase shift between neighbors.
    const float x[4] = {190, 546, 852, 1209};
    const float y[4] = {511, 582, 582, 511};
    const float size[4] = {1.2f, 0.8f, 0.8f, 1.2f};
    for (int i = 0; i < 4; ++i) {
        details[3].ResetTransform();
        float scale = Sin((i + 4) * frame + i * 90) * 0.1f + size[i];
        ScaleSprite(details[3], scale, scale, 1);
        details[3].Translate(x[i] - 700.0, y[i] - 860.0, 0);
        details[3].Translate(offset.x, offset.y, 0);
        g_Camera.Apply(details[3], 1, 1);
        details[3].Draw();
    }
    g_Renderer.SetFilterMode(kFilterPoint);
    g_Renderer.SetBlendMode(kBlendAlpha);
}

void BG16::DrawFront() {
    g_Renderer.SetDepth(true, false);
    g_Renderer.SetDepthFunc(D3DCMP_GREATER);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    g_Renderer.SetFilterMode(kFilterLinear);
    g_Renderer.SetBlendMode(kBlendAdd);
    float height = (Sin(frame * 2) + 6.0) * 0.1f;
    details[2].ResetTransform();
    ScaleSprite(details[2], 2, height, 1);
    details[2].Translate(offset.x, offset.y, 0.1f);
    g_Camera.Apply(details[2], 1, 1);
    details[2].Draw();

    details[2].ResetTransform();
    ScaleSprite(details[2], -2, height, 1);
    details[2].Translate(offset.x, offset.y, 0.1f);
    g_Camera.Apply(details[2], 1, 1);
    details[2].Draw();
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
    g_Renderer.SetFilterMode(kFilterPoint);
    g_Renderer.SetBlendMode(kBlendAlpha);
    g_Renderer.SetDepthFunc(D3DCMP_ALWAYS);
    g_Renderer.SetDepth(false, false);
}

void BG16::DrawBack() {
    DrawTiles();
}

void BG16::TransformShadow(CEffectSprite& sprite) {
    ProjectShadow(sprite, 0x40ffffff);
}
