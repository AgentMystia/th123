#include "graphics/sprite.h"
#include "graphics/gage.h"
#include "graphics/tile.h"
#include "graphics/renderer.h"
#include "graphics/texture_binding.h"
#include "core/math.h"

void CSprite::SetTexture(TextureHandle handle, int x, int y, int w, int h) {
    SetTexture(handle, x, y, w, h, 0, 0);
}

void CSprite::SetTexture(TextureHandle handle, int x, int y, int w, int h, int ox, int oy) {
    width = float(w);
    height = float(h);
    texture = handle;
    transform.origin.x = float(ox);
    transform.origin.y = float(oy);

    unsigned int texture_width, texture_height;
    g_TextureManager.GetSize(handle, &texture_width, &texture_height);

    vertices[0].u = float(x) / texture_width;
    vertices[0].v = float(y) / texture_height;
    vertices[1].u = float(x + w) / texture_width;
    vertices[1].v = vertices[0].v;
    vertices[2].u = vertices[0].u;
    vertices[2].v = float(y + h) / texture_height;
    vertices[3].u = vertices[1].u;
    vertices[3].v = vertices[2].v;
    vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = 0xffffffff;
    vertices[0].z = vertices[1].z = vertices[2].z = vertices[3].z = 0.5f;
    vertices[0].rhw = vertices[1].rhw = vertices[2].rhw = vertices[3].rhw = 1;
    transform.scale.x = transform.scale.y = 1;
    transform.rotation = 0;
}

void CSprite::Draw(float left, float top, float right, float bottom) {
    vertices[0].x = left - 0.5f;
    vertices[0].y = top - 0.5f;
    vertices[1].x = right - 0.5f;
    vertices[1].y = top - 0.5f;
    vertices[2].x = left - 0.5f;
    vertices[2].y = bottom - 0.5f;
    vertices[3].x = right - 0.5f;
    vertices[3].y = bottom - 0.5f;
    g_Renderer.Draw(texture, D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(SpriteVertex),
                    D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
}

template<class Quad>
static __forceinline void PlaceQuad(Quad& quad, float x, float y) {
    quad.vertices[0].x = x - quad.transform.origin.x * quad.transform.scale.x - 0.5f;
    quad.vertices[0].y = y - quad.transform.origin.y * quad.transform.scale.y - 0.5f;
    quad.vertices[1].x = quad.vertices[0].x + quad.width * quad.transform.scale.x;
    quad.vertices[1].y = quad.vertices[0].y;
    quad.vertices[2].x = quad.vertices[0].x;
    quad.vertices[2].y = quad.vertices[0].y + quad.height * quad.transform.scale.y;
    quad.vertices[3].x = quad.vertices[1].x;
    quad.vertices[3].y = quad.vertices[2].y;
}

template<class Quad>
static __forceinline void RotateQuad(Quad& quad, float x, float y) {
    if (quad.transform.rotation != 0) {
        float c = Cos(quad.transform.rotation);
        float s = Sin(quad.transform.rotation);
        for (int i = 0; i < 4; ++i) {
            float px = quad.vertices[i].x;
            float py = quad.vertices[i].y;
            quad.vertices[i].x = x + (px - x) * c - (py - y) * s;
            quad.vertices[i].y = y + (px - x) * s + (py - y) * c;
        }
    }
}

__forceinline void CSprite::DrawAt(float x, float y, unsigned long format) {
    PlaceQuad(*this, x, y);
    RotateQuad(*this, x, y);
    BindTexture(g_TextureManager, texture, 0);
    g_Renderer.Submit(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(SpriteVertex), format);
}

void CSprite::Draw(float x, float y) {
    DrawAt(x, y, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
}

void CSprite::DrawWorld(float x, float y) {
    DrawAt(x, y, D3DFVF_XYZW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
}

void CTile::SetTexture(TextureHandle handle, int x, int y, int w, int h) {
    SetTexture(handle, x, y, w, h, 0, 0);
}

void CTile::SetTexture(TextureHandle handle, int x, int y, int w, int h, int ox, int oy) {
    texture = handle;
    width = float(w);
    height = float(h);
    transform.origin.x = float(ox);
    transform.origin.y = float(oy);

    unsigned int texture_width, texture_height;
    g_TextureManager.GetSize(handle, &texture_width, &texture_height);
    vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = 0xffffffff;
    uv_origin.x = float(x) / texture_width;
    uv_origin.y = float(y) / texture_height;
    uv_step.x = width / texture_width;
    uv_step.y = height / texture_height;

    vertices[0].z = 0.5f;
    vertices[0].rhw = 1;
    vertices[1].z = 0.5f;
    vertices[1].rhw = 1;
    vertices[2].z = 0.5f;
    vertices[2].rhw = 1;
    vertices[3].z = 0.5f;
    vertices[3].rhw = 1;
    transform.scale.x = transform.scale.y = 1;
    transform.rotation = 0;
}

template class TGageValue<int*>;
template class TGageValue<short*>;

void CGage::Draw(float x, float y) {
    if (!value) {
        return;
    }
    float fill = value->Fraction();
    if (fill <= 0) {
        return;
    }
    if (fill >= 1) {
        fill = 1;
    }

    switch (direction) {
    case kFromRight:
        vertices[1].x = x - transform.origin.x * transform.scale.x
                      + width * transform.scale.x - 0.5f;
        vertices[1].y = y - transform.origin.y * transform.scale.y - 0.5f;
        vertices[0].x = vertices[1].x - width * fill * transform.scale.x;
        vertices[0].y = vertices[1].y;
        vertices[2].x = vertices[0].x;
        vertices[2].y = vertices[0].y + height * transform.scale.y;
        vertices[3].x = vertices[1].x;
        vertices[3].y = vertices[2].y;
        vertices[0].u = vertices[1].u - uv_width * fill;
        vertices[2].u = vertices[0].u;
        break;

    case kFromBottom:
        vertices[2].x = x - transform.origin.x * transform.scale.x - 0.5f;
        vertices[2].y = y - transform.origin.y * transform.scale.y - 0.5f
                      + transform.scale.y * height;
        vertices[3].x = vertices[2].x + width * transform.scale.x;
        vertices[3].y = vertices[2].y;
        vertices[0].x = vertices[2].x;
        vertices[0].y = vertices[2].y - fill * height * transform.scale.y;
        vertices[1].x = vertices[3].x;
        vertices[1].y = vertices[0].y;
        vertices[0].v = vertices[2].v - uv_height * fill;
        vertices[1].v = vertices[0].v;
        break;

    case kFromLeft:
        vertices[0].x = x - transform.origin.x * transform.scale.x - 0.5f;
        vertices[0].y = y - transform.origin.y * transform.scale.y - 0.5f;
        vertices[1].x = vertices[0].x + width * fill * transform.scale.x;
        vertices[1].y = vertices[0].y;
        vertices[2].x = vertices[0].x;
        vertices[2].y = vertices[0].y + height * transform.scale.y;
        vertices[3].x = vertices[1].x;
        vertices[3].y = vertices[2].y;
        vertices[0].u = vertices[1].u - uv_width * fill;
        vertices[2].u = vertices[0].u;
        break;
    }

    RotateQuad(*this, x, y);
    g_Renderer.Draw(texture, D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(SpriteVertex),
                    D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
}

// This slot shares the base screen-space sprite path, including its vertex format.
void CGage::DrawWorld(float x, float y) {
    DrawAt(x, y, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
}
