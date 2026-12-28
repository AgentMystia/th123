#pragma once

#include "core/vector.h"
#include "graphics/texture.h"

// Screen-space vertex submitted as XYZRHW, DIFFUSE, TEX1.
struct SpriteVertex {
    float x;
    float y;
    float z;
    float rhw;
    unsigned long color;
    float u;
    float v;
};

TH123_SIZE(SpriteVertex, 0x1c);
TH123_SIZE(Vec3, 0xc);

struct IColor {
    virtual ~IColor() {}
    virtual void SetColor(unsigned long color) = 0;
    virtual void SetColors(const unsigned long* colors) = 0;
    virtual void MultiplyColor(unsigned long color) = 0;
};

class CSpriteBase : public IColor {
public:
    CSpriteBase() : texture(0) {}
    virtual ~CSpriteBase() {}

    virtual void SetColor(unsigned long color) {
        vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = color;
    }

    virtual void SetColors(const unsigned long* colors);
    virtual void MultiplyColor(unsigned long color);

    TextureHandle texture;
    // Triangle strip order is top left, top right, bottom left, bottom right.
    SpriteVertex vertices[4];
    // CSpriteEx normalizes against the full texture. CSprite and CTile store region sizes.
    float width;
    float height;
};

TH123_SIZE(CSpriteBase, 0x80);
TH123_OFFSET(CSpriteBase, texture, 0x04);
TH123_OFFSET(CSpriteBase, vertices, 0x08);
TH123_OFFSET(CSpriteBase, width, 0x78);

// Shared 2D transform of ordinary sprites and tiles. Rotation is measured in degrees.
struct SpriteTransform {
    SpriteTransform() {}

    SpriteTransform(const SpriteTransform& other) {
        *this = other;
    }

    // Preserve the individual floating-point assignments of copied sprites.
    SpriteTransform& operator=(const SpriteTransform& other) {
        origin.x = other.origin.x;
        origin.y = other.origin.y;
        scale.x = other.scale.x;
        scale.y = other.scale.y;
        rotation = other.rotation;
        return *this;
    }

    Vec2 origin;
    Vec2 scale;
    float rotation;
};

TH123_SIZE(SpriteTransform, 0x14);
TH123_OFFSET(SpriteTransform, origin, 0x00);
TH123_OFFSET(SpriteTransform, scale, 0x08);
TH123_OFFSET(SpriteTransform, rotation, 0x10);

class CSprite : public CSpriteBase {
public:
    virtual ~CSprite() {}
    virtual void SetTexture(TextureHandle handle, int x, int y, int width, int height);
    virtual void SetTexture(TextureHandle handle, int x, int y, int width, int height,
                            int origin_x, int origin_y);
    virtual void Draw(float x, float y);
    virtual void Draw(float left, float top, float right, float bottom);
    // Submit homogeneous coordinates for the device transform.
    virtual void DrawWorld(float x, float y);

    void SetOrigin(float x, float y) {
        transform.origin.x = x;
        transform.origin.y = y;
    }

    void SetScale(float x, float y) {
        transform.scale.x = x;
        transform.scale.y = y;
    }

    SpriteTransform transform;

protected:
    void DrawAt(float x, float y, unsigned long format);
};

TH123_SIZE(CSprite, 0x94);
TH123_OFFSET(CSprite, transform, 0x80);

class CSpriteEx : public CSpriteBase {
public:
    void SetTexture(TextureHandle texture, int x, int y, int width, int height);
    void SetTexture(TextureHandle texture, int x, int y, int width, int height,
                    int origin_x, int origin_y);
    void SetRect(float x, float y, float width, float height, float origin_x, float origin_y);
    void SetUV(float x, float y);

    // Reset copies the stored corners to the working quad. Commit saves the changed quad.
    void ResetTransform();
    void CommitTransform();
    void Translate(float x, float y, float z);
    void ScaleX(float scale);
    void ScaleX(float scale, float origin);
    void ScaleY(float scale);
    void ScaleY(float scale, float origin);
    void ScaleZ(float scale);
    void ScaleZ(float scale, float origin);
    void Scale(float x, float y, float z, float origin_x, float origin_y, float origin_z) {
        ScaleX(x, origin_x);
        ScaleY(y, origin_y);
        ScaleZ(z, origin_z);
    }
    void Rotate(float x, float y, float z, float origin_x, float origin_y, float origin_z);
    void Draw();
    void DrawWorld();

    Vec3 corners[4];
    Vec3 transformed[4];
    float uv_width;
    float uv_height;

private:
    void DrawWithFormat(unsigned long format);
};

TH123_SIZE(CSpriteEx, 0xe8);
TH123_OFFSET(CSpriteEx, corners, 0x80);
TH123_OFFSET(CSpriteEx, transformed, 0xb0);
TH123_OFFSET(CSpriteEx, uv_width, 0xe0);
