#include "effects/sprite_effects.h"
#include "battle/effect_sprite.h"

#pragma warning(push)
#pragma warning(disable: 4819)
#include <d3dx9.h>
#pragma warning(pop)

CBaseEffect g_SpriteEffect;
CBaseEffect g_SecondarySpriteEffect;
extern const unsigned char g_SpriteEffectSource[0x1b20];
extern const unsigned char g_SecondaryEffectSource[0x684];

bool InitializeSpriteEffects() {
    // Both creations run even when the first one fails.
    bool success = true;
    success &= g_SpriteEffect.Create(g_SpriteEffectSource, sizeof(g_SpriteEffectSource));
    success &= g_SecondarySpriteEffect.Create(g_SecondaryEffectSource,
                                              sizeof(g_SecondaryEffectSource));
    return success;
}

void ReleaseSpriteEffects() {
    g_SpriteEffect.Release();
    g_SecondarySpriteEffect.Release();
}

enum SpritePass {
    kColorPass = 0,
    kTintPass = 1,
    kGrayscalePass = 2,
    kRegionPass = 4,
    kRegionColorPass = 5,
    kRegionGrayscalePass = 6
};

static __forceinline void SetRegion(ID3DXEffect* effect, float x, float y,
                                    float width, float height) {
    effect->SetFloat("x", x);
    effect->SetFloat("y", y);
    effect->SetFloat("width", width);
    effect->SetFloat("height", height);
}

static __forceinline void DrawPass(CEffectSprite& sprite, ID3DXEffect* effect, SpritePass pass) {
    effect->CommitChanges();
    effect->Begin(0, 0);
    effect->BeginPass(pass);
    if (pass >= kRegionPass) {
        sprite.DrawWorld();
    } else {
        sprite.Draw();
    }
    effect->EndPass();
    effect->End();
}

void CEffectSprite::DrawColor(float red, float green, float blue) {
    if (red == 0 && green == 0 && blue == 0) {
        Draw();
        return;
    }
    ID3DXEffect* effect = g_SpriteEffect.effect;
    D3DXVECTOR4 color(red, green, blue, 0);
    effect->SetVector("v4Arg0", &color);
    DrawPass(*this, effect, kColorPass);
}

void CEffectSprite::DrawTint(float alpha, float red, float green, float blue) {
    if (alpha != 0) {
        ID3DXEffect* effect = g_SpriteEffect.effect;
        D3DXVECTOR4 color(red, green, blue, alpha);
        effect->SetVector("v4Arg0", &color);
        DrawPass(*this, effect, kTintPass);
    } else {
        Draw();
    }
}

void CEffectSprite::DrawGrayscale(float red, float green, float blue) {
    ID3DXEffect* effect = g_SpriteEffect.effect;
    D3DXVECTOR4 color(red, green, blue, 0);
    effect->SetVector("v4Arg0", &color);
    DrawPass(*this, effect, kGrayscalePass);
}

void CEffectSprite::DrawRegion(float x, float y, float width, float height) {
    ID3DXEffect* effect = g_SpriteEffect.effect;
    SetRegion(effect, x, y, width, height);
    DrawPass(*this, effect, kRegionPass);
}

void CEffectSprite::DrawRegionColor(float x, float y, float width, float height,
                                    float red, float green, float blue) {
    if (red == 0 && green == 0 && blue == 0) {
        DrawRegion(x, y, width, height);
        return;
    }
    ID3DXEffect* effect = g_SpriteEffect.effect;
    SetRegion(effect, x, y, width, height);
    D3DXVECTOR4 color(red, green, blue, 0);
    effect->SetVector("v4Arg0", &color);
    DrawPass(*this, effect, kRegionColorPass);
}

void CEffectSprite::DrawRegionGrayscale(float x, float y, float width, float height,
                                        float red, float green, float blue) {
    ID3DXEffect* effect = g_SpriteEffect.effect;
    SetRegion(effect, x, y, width, height);
    D3DXVECTOR4 color(red, green, blue, 0);
    effect->SetVector("v4Arg0", &color);
    DrawPass(*this, effect, kRegionGrayscalePass);
}
