#pragma once

// Define CINTERFACE before including the Direct3D headers. Both the renderer
// test and the loading scenes send their real vertex data through these calls.
#include "test_device.h"
#include "graphics/renderer.h"
#include "graphics/sprite.h"

#include <assert.h>
#include <string.h>

CRenderer g_Renderer;
CTextureManager g_TextureManager;

struct DrawCall {
    D3DPRIMITIVETYPE type;
    DWORD fvf;
    UINT count;
    UINT stride;
    TextureHandle texture;
    SpriteVertex vertices[4];
};

static const int kMaxDraws = 96;

struct DeviceLog {
    HRESULT begin_result;
    HRESULT present_result;
    int begins;
    int ends;
    int presents;
    DWORD clear_flags;
    D3DCOLOR clear_color;
    DWORD clear_stencil;
    DWORD states[256];
    int state_writes;
    DWORD sampler[16];
    int sampler_writes;
    DWORD texture_stage;
    int unbinds;
    int binds;
    DWORD fvf;
    DrawCall draws[kMaxDraws];
    int draw_count;
};

static DeviceLog g_Log;
static IDirect3DTexture9 g_TestTexture;

static HRESULT WINAPI Begin(IDirect3DDevice9*) {
    ++g_Log.begins;
    return g_Log.begin_result;
}

static HRESULT WINAPI End(IDirect3DDevice9*) {
    ++g_Log.ends;
    return D3D_OK;
}

static HRESULT WINAPI Present(IDirect3DSwapChain9*, const RECT* source, const RECT* dest,
                              HWND window, const RGNDATA* dirty, DWORD flags) {
    assert(!source && !dest && !window && !dirty);
    assert(flags == D3DPRESENT_DONOTWAIT);
    ++g_Log.presents;
    return g_Log.present_result;
}

static HRESULT WINAPI Clear(IDirect3DDevice9*, DWORD count, const D3DRECT* rects, DWORD flags,
                            D3DCOLOR color, float depth, DWORD stencil) {
    assert(!count && !rects && depth == 1.0f);
    g_Log.clear_flags = flags;
    g_Log.clear_color = color;
    g_Log.clear_stencil = stencil;
    return D3D_OK;
}

static HRESULT WINAPI SetState(IDirect3DDevice9*, D3DRENDERSTATETYPE state, DWORD value) {
    assert(state < 256);
    g_Log.states[state] = value;
    ++g_Log.state_writes;
    return D3D_OK;
}

static HRESULT WINAPI SetSampler(IDirect3DDevice9*, DWORD stage, D3DSAMPLERSTATETYPE state,
                                 DWORD value) {
    assert(stage == 0 && state < 16);
    g_Log.sampler[state] = value;
    ++g_Log.sampler_writes;
    return D3D_OK;
}

static HRESULT WINAPI SetStage(IDirect3DDevice9*, DWORD stage, D3DTEXTURESTAGESTATETYPE state,
                               DWORD value) {
    assert(stage == 0 && state == D3DTSS_ALPHAOP && value == D3DTOP_MODULATE);
    return D3D_OK;
}

static HRESULT WINAPI SetTexture(IDirect3DDevice9*, DWORD stage, IDirect3DBaseTexture9* texture) {
    assert(stage < CTextureManager::kStageCount);
    g_Log.texture_stage = stage;
    if (texture) {
        assert(static_cast<void*>(texture) == &g_TestTexture);
        ++g_Log.binds;
    } else {
        ++g_Log.unbinds;
    }
    return D3D_OK;
}

static HRESULT WINAPI SetFormat(IDirect3DDevice9*, DWORD fvf) {
    g_Log.fvf = fvf;
    return D3D_OK;
}

static HRESULT WINAPI Draw(IDirect3DDevice9*, D3DPRIMITIVETYPE type, UINT count, const void* data,
                           UINT stride) {
    assert(g_Log.draw_count < kMaxDraws);
    DrawCall& draw = g_Log.draws[g_Log.draw_count++];
    draw.type = type;
    draw.fvf = g_Log.fvf;
    draw.count = count;
    draw.stride = stride;
    draw.texture = g_TextureManager.bound[0];

    UINT vertex_count = type == D3DPT_LINELIST ? count * 2 : count + 2;
    assert(vertex_count <= 4 && stride <= sizeof(SpriteVertex));
    for (UINT i = 0; i < vertex_count; ++i) {
        memcpy(&draw.vertices[i], static_cast<const unsigned char*>(data) + i * stride, stride);
    }
    return D3D_OK;
}

// The pipeline test links the texture manager. Scene fixtures only track handles.
#ifndef TH123_TEST_TEXTURE_BIND
void CTextureManager::Bind(TextureHandle texture, unsigned int stage) {
    assert(stage < kStageCount);
    bound[stage] = texture;
}
#endif

static void AttachDevice() {
    static IDirect3DDevice9Vtbl methods;
    static IDirect3DSwapChain9Vtbl swap_methods;
    static IDirect3DDevice9 device;
    static IDirect3DSwapChain9 swap;
    methods.BeginScene = Begin;
    methods.EndScene = End;
    methods.Clear = Clear;
    methods.SetRenderState = SetState;
    methods.SetSamplerState = SetSampler;
    methods.SetTextureStageState = SetStage;
    methods.SetTexture = SetTexture;
    methods.SetFVF = SetFormat;
    methods.DrawPrimitiveUP = Draw;
    swap_methods.Present = Present;
    device.lpVtbl = &methods;
    swap.lpVtbl = &swap_methods;
    g_GraphicsDevice.device = &device;
    g_GraphicsDevice.swap_chain = &swap;
    g_Renderer.device = &device;
}
