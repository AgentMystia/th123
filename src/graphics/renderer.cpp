#include "graphics/renderer.h"
#include "graphics/present.h"

bool CRenderer::BeginScene() {
    if (TryEnterCriticalSection(&g_GraphicsDevice.lock.section) > 0) {
        if (g_GraphicsDevice.device->BeginScene() == D3D_OK) {
            return true;
        }
        LeaveCriticalSection(&g_GraphicsDevice.lock.section);
    }
    return false;
}

void CRenderer::EndScene() {
    device->EndScene();
    LeaveCriticalSection(&g_GraphicsDevice.lock.section);
}

bool CRenderer::Present() {
    return PresentPendingFrame();
}

void CRenderer::Clear() {
    g_GraphicsDevice.device->Clear(0, 0, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, clear_color, 1.0f, 0);
}

void CRenderer::Draw(D3DPRIMITIVETYPE type, unsigned int count, const void* vertices,
                     unsigned int stride, DWORD fvf) {
    Submit(type, count, vertices, stride, fvf);
}

void CRenderer::Draw(TextureHandle texture, D3DPRIMITIVETYPE type, unsigned int count,
                     const void* vertices, unsigned int stride, DWORD fvf) {
    g_TextureManager.Bind(texture);
    Submit(type, count, vertices, stride, fvf);
}

struct ColorVertex {
    enum { kFVF = D3DFVF_XYZRHW | D3DFVF_DIFFUSE };

    float x;
    float y;
    float z;
    float rhw;
    D3DCOLOR color;
};

TH123_SIZE(ColorVertex, 0x14);

// D3D9 samples at integer pixel centers. Shift the quad and line edges by half a pixel.
void CRenderer::DrawLine(float x1, float y1, float x2, float y2, D3DCOLOR color) {
    ColorVertex line[2];
    line[0].x = x1 - 0.5f;
    line[1].x = x2 - 0.5f;
    line[0].y = y1 - 0.5f;
    line[1].y = y2 - 0.5f;
    line[0].z = line[1].z = 0;
    line[0].rhw = line[1].rhw = 1;
    line[0].color = line[1].color = color;

    Draw(0, D3DPT_LINELIST, 1, line, sizeof(ColorVertex), ColorVertex::kFVF);
}

void CRenderer::DrawRect(const RECT& rect, D3DCOLOR color, bool filled) {
    DrawRect(float(rect.left), float(rect.top), float(rect.right), float(rect.bottom),
             color, filled);
}

void CRenderer::DrawRect(float left, float top, float right, float bottom, D3DCOLOR color,
                         bool filled) {
    if (!filled) {
        DrawLine(left, top, left, bottom, color);
        DrawLine(right, top, right, bottom, color);
        DrawLine(left, top, right, top, color);
        DrawLine(left, bottom, right, bottom, color);
        return;
    }
    ColorVertex quad[4];
    quad[0].x = left - 0.5f;
    quad[0].y = top - 0.5f;
    quad[1].x = right - 0.5f;
    quad[1].y = top - 0.5f;
    quad[2].x = left - 0.5f;
    quad[2].y = bottom - 0.5f;
    quad[3].x = right - 0.5f;
    quad[3].y = bottom - 0.5f;
    for (int i = 0; i < 4; ++i) {
        quad[i].z = 0.5f;
    }
    quad[0].rhw = quad[1].rhw = quad[2].rhw = quad[3].rhw = 1;
    quad[0].color = quad[1].color = quad[2].color = quad[3].color = color;

    Draw(0, D3DPT_TRIANGLESTRIP, 2, quad, sizeof(ColorVertex), ColorVertex::kFVF);
}
