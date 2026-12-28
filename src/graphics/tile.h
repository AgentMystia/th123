#pragma once

#include "graphics/sprite.h"

class CTile : public CSpriteBase {
public:
    CTile() {}

    CTile(const CTile& other) : CSpriteBase(other), transform(other.transform) {
        uv_origin.x = other.uv_origin.x;
        uv_origin.y = other.uv_origin.y;
        uv_step.x = other.uv_step.x;
        uv_step.y = other.uv_step.y;
    }

    void SetTexture(TextureHandle handle, int x, int y, int width, int height);
    void SetTexture(TextureHandle handle, int x, int y, int width, int height,
                    int origin_x, int origin_y);
    void Draw(float x, float y, int column, int row);

    SpriteTransform transform;
    Vec2 uv_origin;
    Vec2 uv_step;
};

TH123_SIZE(CTile, 0xa4);
TH123_OFFSET(CTile, transform, 0x80);
TH123_OFFSET(CTile, uv_origin, 0x94);
TH123_OFFSET(CTile, uv_step, 0x9c);
