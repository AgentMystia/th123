#pragma once

#include "graphics/texture.h"

#pragma warning(push)
#pragma warning(disable: 4819)
#include <d3d9.h>
#pragma warning(pop)

enum BlendMode {
    kBlendUnknown,
    kBlendAlpha,
    kBlendAdd,
    kBlendSubtract,
    kBlendMultiply
};

enum FilterMode {
    kFilterUnknown,
    kFilterPoint,
    kFilterLinear
};

enum StencilMode {
    kStencilUnknown,
    kStencilEnable,
    kStencilWrite,
    kStencilTest,
    kStencilClear
};

struct RenderState {
    BlendMode blend;
    FilterMode filter;
    D3DCULL cull;
    StencilMode stencil;
    bool depth_test;
    bool depth_write;
    D3DCMPFUNC depth_func;
    bool alpha_blend;
    bool alpha_test;
    unsigned char stencil_value;
};

TH123_SIZE(RenderState, 0x1c);
TH123_OFFSET(RenderState, depth_func, 0x14);
TH123_OFFSET(RenderState, alpha_blend, 0x18);

struct IRestore {
    virtual void OnDeviceLost() = 0;
    virtual void OnDeviceReset() = 0;
};

class CRenderer : public IRestore {
public:
    CRenderer() { state.depth_func = D3DCMP_LESSEQUAL; }
    ~CRenderer() {}

    static bool Initialize();
    virtual void OnDeviceLost();
    virtual void OnDeviceReset();

    // A successful BeginScene holds the device lock until EndScene.
    bool BeginScene();
    void EndScene();
    static bool Present();
    void Clear();

    void Draw(D3DPRIMITIVETYPE type, unsigned int count, const void* vertices,
              unsigned int stride, DWORD fvf);

    void Draw(TextureHandle texture, D3DPRIMITIVETYPE type, unsigned int count,
              const void* vertices, unsigned int stride, DWORD fvf);

    template<class Vertex>
    __forceinline void DrawQuad(TextureHandle texture, const Vertex (&vertices)[4], DWORD fvf) {
        g_TextureManager.Bind(texture);
        Submit(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(Vertex), fvf);
    }

    void DrawLine(float x1, float y1, float x2, float y2, D3DCOLOR color);
    void DrawRect(const RECT& rect, D3DCOLOR color, bool filled);
    void DrawRect(float left, float top, float right, float bottom, D3DCOLOR color, bool filled);

    void SetSamplerState(DWORD sampler, D3DSAMPLERSTATETYPE state, DWORD value);
    void SetFilterMode(FilterMode mode);
    void SetBlendMode(BlendMode mode);
    void SetAlpha(bool blend, bool test);
    void SetDepth(bool test, bool write);
    void SetDepthFunc(D3DCMPFUNC func);
    void SetCullMode(D3DCULL mode);
    void SetStencil(StencilMode mode, unsigned char value);

    IDirect3DDevice9* device;
    unsigned char unknown_08[4];
    RenderState state;
    unsigned char unknown_28[2];
    bool present_pending;
    unsigned char unknown_2b;
    unsigned int unknown_2c;
    D3DCOLOR clear_color;

private:
    friend class CSprite;
    friend class CTile;

    // Basic sprites and tiles bind their own texture before submitting the quad.
    void Submit(D3DPRIMITIVETYPE type, unsigned int count, const void* vertices,
                unsigned int stride, DWORD fvf) {
        IDirect3DDevice9_SetFVF(device, fvf);
        IDirect3DDevice9_DrawPrimitiveUP(device, type, count, vertices, stride);
    }
};

TH123_OFFSET(CRenderer, device, 0x04);
TH123_OFFSET(CRenderer, state, 0x0c);
TH123_OFFSET(CRenderer, present_pending, 0x2a);
TH123_OFFSET(CRenderer, clear_color, 0x30);

extern CRenderer g_Renderer;
