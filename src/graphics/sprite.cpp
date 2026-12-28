#include "graphics/sprite.h"
#include "graphics/renderer.h"
#include "core/math.h"

#include <string.h>

void CSpriteBase::SetColors(const unsigned long* colors) {
    for (int i = 0; i < 4; ++i) {
        vertices[i].color = colors[i];
    }
}

void CSpriteBase::MultiplyColor(unsigned long color) {
    // Modulation is uniform. Even a gradient takes its base from the first corner.
    unsigned long base = vertices[0].color;
    unsigned long result;
    unsigned char* channels = reinterpret_cast<unsigned char*>(&result);
    for (int i = 0; i < 4; ++i) {
        channels[i] = static_cast<unsigned char>(color >> (8 * i))
                    * static_cast<unsigned char>(base >> (8 * i)) / 255;
    }
    vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = result;
}

void CSpriteEx::SetTexture(TextureHandle handle, int x, int y, int region_width, int region_height,
                           int origin_x, int origin_y) {
    texture = handle;
    if (texture) {
        unsigned int w, h;
        g_TextureManager.GetSize(texture, &w, &h);
        width = float(w);
        height = float(h);
    } else {
        width = height = 0;
    }

    corners[0].z = corners[1].z = corners[2].z = corners[3].z = 0;
    vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = 0xffffffff;
    SetRect(float(x), float(y), float(region_width), float(region_height),
            float(origin_x), float(origin_y));
}

void CSpriteEx::SetTexture(TextureHandle handle, int x, int y, int width, int height) {
    SetTexture(handle, x, y, width, height, 0, 0);
}

void CSpriteEx::SetRect(float x, float y, float region_width, float region_height,
                        float origin_x, float origin_y) {
    if (texture) {
        uv_width = region_width / width;
        uv_height = region_height / height;
        SetUV(x, y);
    } else {
        uv_width = uv_height = 0;
    }

    corners[0].x = -origin_x;
    corners[0].y = -origin_y;
    corners[1].x = region_width - origin_x;
    corners[1].y = corners[0].y;
    corners[2].x = corners[0].x;
    corners[2].y = region_height - origin_y;
    corners[3].x = corners[1].x;
    corners[3].y = corners[2].y;
}

__forceinline void CSpriteEx::SetUV(float x, float y) {
    vertices[0].u = x / width;
    vertices[0].v = y / height;
    vertices[1].u = vertices[0].u + uv_width;
    vertices[1].v = vertices[0].v;
    vertices[2].u = vertices[0].u;
    vertices[2].v = vertices[0].v + uv_height;
    vertices[3].u = vertices[1].u;
    vertices[3].v = vertices[2].v;
}

void CSpriteEx::ResetTransform() {
    memcpy(transformed, corners, sizeof(corners));
}

void CSpriteEx::CommitTransform() {
    memcpy(corners, transformed, sizeof(corners));
}

static void TranslatePoint(Vec3& point, float x, float y, float z) {
    point.x += x;
    point.y += y;
    point.z += z;
}

void CSpriteEx::Translate(float x, float y, float z) {
    TranslatePoint(transformed[0], x, y, z);
    TranslatePoint(transformed[1], x, y, z);
    TranslatePoint(transformed[2], x, y, z);
    TranslatePoint(transformed[3], x, y, z);
}

void CSpriteEx::ScaleX(float scale) {
    transformed[0].x *= scale;
    transformed[1].x *= scale;
    transformed[2].x *= scale;
    transformed[3].x *= scale;
}

void CSpriteEx::ScaleX(float scale, float origin) {
    for (int i = 0; i < 4; ++i) {
        transformed[i].x = (transformed[i].x - origin) * scale + origin;
    }
}

void CSpriteEx::ScaleY(float scale) {
    transformed[0].y *= scale;
    transformed[1].y *= scale;
    transformed[2].y *= scale;
    transformed[3].y *= scale;
}

void CSpriteEx::ScaleY(float scale, float origin) {
    for (int i = 0; i < 4; ++i) {
        transformed[i].y = (transformed[i].y - origin) * scale + origin;
    }
}

void CSpriteEx::ScaleZ(float scale) {
    transformed[0].z *= scale;
    transformed[1].z *= scale;
    transformed[2].z *= scale;
    transformed[3].z *= scale;
}

void CSpriteEx::ScaleZ(float scale, float origin) {
    for (int i = 0; i < 4; ++i) {
        transformed[i].z = (transformed[i].z - origin) * scale + origin;
    }
}

// Positive angles follow the screen coordinates. Apply the rotations in Z, Y, X order.
void CSpriteEx::Rotate(float x, float y, float z, float origin_x, float origin_y, float origin_z) {
    float c, s;
    float dx, dy, dz;

    if (z != 0) {
        c = Cos(z);
        s = Sin(z);
        for (int i = 0; i < 4; ++i) {
            dy = transformed[i].y - origin_y;
            dx = transformed[i].x - origin_x;
            transformed[i].y = origin_y + dx * s + dy * c;
            transformed[i].x = origin_x + dx * c - dy * s;
        }
    }

    if (y != 0) {
        c = Cos(y);
        s = Sin(y);
        for (int i = 0; i < 4; ++i) {
            dx = transformed[i].x - origin_x;
            dz = transformed[i].z - origin_z;
            transformed[i].x = origin_x + dz * s + dx * c;
            transformed[i].z = origin_z + dz * c - dx * s;
        }
    }

    if (x != 0) {
        c = Cos(x);
        s = Sin(x);
        for (int i = 0; i < 4; ++i) {
            dy = transformed[i].y - origin_y;
            dz = transformed[i].z - origin_z;
            transformed[i].y = origin_y + dz * s + dy * c;
            transformed[i].z = origin_z + dz * c - dy * s;
        }
    }
}

__forceinline void CSpriteEx::DrawWithFormat(unsigned long format) {
    for (int i = 0; i < 4; ++i) {
        vertices[i].x = transformed[i].x - 0.5f;
        vertices[i].y = transformed[i].y - 0.5f;
    }
    for (int i = 0; i < 4; ++i) {
        vertices[i].z = transformed[i].z + 0.5f;
    }
    vertices[0].rhw = vertices[1].rhw = vertices[2].rhw = vertices[3].rhw = 1;
    g_Renderer.Draw(texture, D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(SpriteVertex), format);
}

void CSpriteEx::Draw() {
    DrawWithFormat(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
}

void CSpriteEx::DrawWorld() {
    DrawWithFormat(D3DFVF_XYZW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
}
