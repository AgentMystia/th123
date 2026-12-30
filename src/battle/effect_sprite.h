#pragma once

#include "core/vector.h"
#include "graphics/sprite.h"

struct EffectColor {
    unsigned char blue;
    unsigned char green;
    unsigned char red;
    unsigned char alpha;
};

enum EffectRenderMode {
    kNormal,
    kGrayscale,
    kTint,
    kColor
};

class CEffectSprite : public CSpriteEx {
public:
    void DrawGrayscale(float red, float green, float blue);
    void DrawTint(float alpha, float red, float green, float blue);
    void DrawColor(float red, float green, float blue);

    void DrawRegion(float x, float y, float width, float height);
    void DrawRegionColor(float x, float y, float width, float height,
                         float red, float green, float blue);
    void DrawRegionGrayscale(float x, float y, float width, float height,
                             float red, float green, float blue);
};

TH123_SIZE(CEffectSprite, 0xe8);

extern unsigned char g_StencilValue;

class SpriteMask {
public:
    void Begin();
    void End();

    CSpriteEx sprite;
    Vec2 position;
    Vec2 origin;
    Vec2 scale;
    float rotation;
    char direction;
};

TH123_SIZE(SpriteMask, 0x108);
TH123_OFFSET(SpriteMask, direction, 0x104);
