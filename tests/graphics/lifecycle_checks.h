#pragma once

// Record device resets and resource lifetimes without creating a real window.
#include "graphics/device.h"

#include "effect_api.h"

#include <algorithm>
#include <assert.h>

static IDirect3D9 g_Direct3D;
static IDirect3DDevice9 g_Device;
static IDirect3DSwapChain9 g_Chain;
static ID3DXEffect g_Effect;
static HRESULT g_CreateResult;
static HRESULT g_ResetResult;
static int g_Creates;
static int g_Clears;

enum Event {
    kLost,
    kDropChain,
    kReset,
    kGetChain,
    kRestored,
    kUnregister,
    kDropEffect,
    kDropDevice,
    kDropDirect3D
};

static Event g_Events[32];
static int g_EventCount;

static void Record(Event event) {
    assert(g_EventCount < 32);
    g_Events[g_EventCount++] = event;
}

// Boundaries outside the matched device lifecycle.
void __stdcall GraphicsDevice::Unregister(IRestore* listener) {
    Record(kUnregister);
    Listeners& listeners = g_GraphicsDevice.listeners;
    Listeners::iterator it = std::find(listeners.begin(), listeners.end(), listener);
    assert(it != listeners.end());
    listeners.erase(it);
}

HRESULT WINAPI D3DXCreateEffect(IDirect3DDevice9* device, const void* source, UINT size,
                                const D3DXMACRO* defines, ID3DXInclude* include, DWORD flags,
                                ID3DXEffectPool* pool, ID3DXEffect** out, ID3DXBuffer** errors) {
    assert(device == &g_Device && source && size == 1);
    assert(!defines && !include && !flags && !pool && !errors);
    assert(g_GraphicsDevice.listeners.size() == 1);
    ++g_Creates;
    if (g_CreateResult == D3D_OK) {
        *out = &g_Effect;
    }
    return g_CreateResult;
}

static HRESULT WINAPI Lost(ID3DXEffect* effect) {
    assert(effect == &g_Effect);
    Record(kLost);
    return D3D_OK;
}

static HRESULT WINAPI Restored(ID3DXEffect* effect) {
    assert(effect == &g_Effect && g_GraphicsDevice.swap_chain == &g_Chain);
    Record(kRestored);
    return D3D_OK;
}

static HRESULT WINAPI Reset(IDirect3DDevice9*, D3DPRESENT_PARAMETERS* params) {
    assert(!g_GraphicsDevice.swap_chain);
    assert(params == &g_GraphicsDevice.presentation);
    Record(kReset);
    return g_ResetResult;
}

static HRESULT WINAPI GetChain(IDirect3DDevice9*, UINT index, IDirect3DSwapChain9** out) {
    assert(index == 0);
    Record(kGetChain);
    *out = &g_Chain;
    return D3D_OK;
}

static ULONG WINAPI DropChain(IDirect3DSwapChain9*) {
    Record(kDropChain);
    return 0;
}

static ULONG WINAPI DropEffect(ID3DXEffect*) {
    Record(kDropEffect);
    return 0;
}

static ULONG WINAPI DropDevice(IDirect3DDevice9*) {
    Record(kDropDevice);
    return 0;
}

static ULONG WINAPI DropDirect3D(IDirect3D9*) {
    Record(kDropDirect3D);
    return 0;
}

static HRESULT WINAPI LifecycleClear(IDirect3DDevice9*, DWORD count, const D3DRECT* rects,
                                     DWORD flags, D3DCOLOR color, float depth, DWORD stencil) {
    assert(!count && !rects && !color && depth == 1 && !stencil);
    assert(flags == (g_Clears % 2 ? D3DCLEAR_STENCIL : D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER));
    ++g_Clears;
    return D3D_OK;
}

static HRESULT WINAPI LifecycleSetState(IDirect3DDevice9*, D3DRENDERSTATETYPE state, DWORD value) {
    assert(state == D3DRS_STENCILMASK && value == 0xff && g_Clears % 2 == 1);
    return D3D_OK;
}

static void Attach() {
    static IDirect3D9Vtbl d3d;
    static IDirect3DDevice9Vtbl device;
    static IDirect3DSwapChain9Vtbl chain;
    static ID3DXEffectVtbl effect;
    d3d.Release = DropDirect3D;
    device.Release = DropDevice;
    device.Reset = Reset;
    device.GetSwapChain = GetChain;
    device.Clear = LifecycleClear;
    device.SetRenderState = LifecycleSetState;
    chain.Release = DropChain;
    effect.Release = DropEffect;
    effect.OnLostDevice = Lost;
    effect.OnResetDevice = Restored;
    g_Direct3D.lpVtbl = &d3d;
    g_Device.lpVtbl = &device;
    g_Chain.lpVtbl = &chain;
    g_Effect.lpVtbl = &effect;
    g_GraphicsDevice.direct3d = &g_Direct3D;
    g_GraphicsDevice.device = &g_Device;
    g_GraphicsDevice.swap_chain = &g_Chain;
}

static void TestLifecycleReset() {
    CBaseEffect effect;
    unsigned char source = 0;
    g_CreateResult = E_FAIL;
    assert(!effect.Create(&source, 1));
    assert(!effect.effect && g_GraphicsDevice.listeners.front() == &effect);
    g_CreateResult = D3D_OK;
    assert(effect.Create(&source, 1));
    assert(!effect.Create(&source, 1));
    assert(g_Creates == 2 && g_GraphicsDevice.listeners.size() == 1);

    g_GraphicsDevice.status = D3DERR_DEVICELOST;
    assert(!GraphicsDevice::Reset() && g_EventCount == 0);
    g_GraphicsDevice.status = D3DERR_DEVICENOTRESET;
    g_GraphicsDevice.presentation.Windowed = TRUE;
    g_GraphicsDevice.display_mode.Format = D3DFMT_R5G6B5;
    g_ResetResult = E_FAIL;
    GraphicsDevice::ToggleFullscreen();
    assert(g_GraphicsDevice.presentation.Windowed);
    assert(g_GraphicsDevice.presentation.BackBufferFormat == D3DFMT_X8R8G8B8);
    assert(!g_GraphicsDevice.swap_chain);
    assert(g_EventCount == 3);
    assert(g_Events[0] == kLost && g_Events[1] == kDropChain && g_Events[2] == kReset);

    g_ResetResult = D3D_OK;
    assert(GraphicsDevice::Reset());
    assert(g_GraphicsDevice.presentation.BackBufferFormat == D3DFMT_R5G6B5);
    assert(g_GraphicsDevice.swap_chain == &g_Chain && g_EventCount == 7);
    assert(g_Events[3] == kLost && g_Events[4] == kReset);
    assert(g_Events[5] == kGetChain && g_Events[6] == kRestored);
    effect.Release();
    assert(g_Events[7] == kUnregister && g_Events[8] == kDropEffect && g_EventCount == 9);
    assert(!effect.effect && g_GraphicsDevice.listeners.empty());
}

static void TestLifecycle() {
    assert(!GraphicsDevice::Reset());
    Attach();
    TestLifecycleReset();

    g_Renderer.clear_color = 0xffffffff;
    g_Renderer.present_pending = true;
    assert(CRenderer::Initialize() && CRenderer::Initialize());
    assert(g_Renderer.device == &g_Device);
    assert(!g_Renderer.clear_color && !g_Renderer.present_pending);
    assert(g_Clears == 4 && g_GraphicsDevice.listeners.size() == 1);
    assert(g_GraphicsDevice.listeners.front() == &g_Renderer);

    GraphicsDevice::Shutdown();
    GraphicsDevice::Shutdown();
    assert(!g_GraphicsDevice.swap_chain && !g_GraphicsDevice.device && !g_GraphicsDevice.direct3d);
    assert(g_EventCount == 12);
    assert(g_Events[9] == kDropChain && g_Events[10] == kDropDevice);
    assert(g_Events[11] == kDropDirect3D);
    g_GraphicsDevice.listeners.clear();
    g_GraphicsDevice.status = D3D_OK;
}
