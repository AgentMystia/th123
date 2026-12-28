#pragma once

#include "battle/environment.h"
#include "battle/effect_sprite.h"

#include <vector>

class BackgroundBase : public Environment {
public:
    enum { kTileColumns = 6, kTileRows = 5, kTileCount = kTileColumns * kTileRows };
    enum FadeState { kAppearing, kVisible, kDisappearing, kHidden };

    BackgroundBase();
    virtual ~BackgroundBase();
    virtual void Update() = 0;
    virtual void DrawFront() = 0;
    virtual void DrawMiddle() = 0;
    virtual void DrawBack() = 0;
    virtual void TransformShadow(CEffectSprite& sprite) = 0;

    // The stage manager chooses the fade direction and signed opacity step.
    void SetFade(FadeState state, float step);
    void UpdateFade();

    void SetTint(float red, float green, float blue) {
        tint.x = red;
        tint.y = green;
        tint.z = blue;
    }

    void SetOffset(float x, float y) {
        offset.x = x;
        offset.y = y;
    }

    // Each layer keeps the texture handles and the matching quads in parallel.
    std::vector<TextureHandle> tile_textures;
    std::vector<CEffectSprite> tiles;
    std::vector<TextureHandle> detail_textures;
    std::vector<CEffectSprite> details;
    Vec2 offset;
    float opacity;
    Vec3 tint;
    FadeState fade;
    float opacity_step;

protected:
    void LoadTiles(int stage, int y_offset, int layout);
    void DrawTiles();

private:
    BackgroundBase(const BackgroundBase&);
    BackgroundBase& operator=(const BackgroundBase&);
};

TH123_SIZE(BackgroundBase, 0x64);
TH123_OFFSET(BackgroundBase, tile_textures, 0x04);
TH123_OFFSET(BackgroundBase, tiles, 0x14);
TH123_OFFSET(BackgroundBase, detail_textures, 0x24);
TH123_OFFSET(BackgroundBase, details, 0x34);
TH123_OFFSET(BackgroundBase, offset, 0x44);
TH123_OFFSET(BackgroundBase, tint, 0x50);
TH123_OFFSET(BackgroundBase, fade, 0x5c);

class BGCommon : public BackgroundBase {
public:
    BGCommon(int stage, int y_offset, int layout);

    virtual ~BGCommon() {}
    virtual void Update() {}
    virtual void DrawFront() {}
    virtual void DrawMiddle() {}
    virtual void DrawBack();
    virtual void TransformShadow(CEffectSprite& sprite);
};

TH123_SIZE(BGCommon, 0x64);
