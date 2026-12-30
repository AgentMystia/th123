#pragma once

#include "framework/asset_mode.h"

#include <assert.h>
#include <string.h>

// The startup path uses ordinary application callbacks with a recording D3D
// device. Refuse both hardware modes to exercise the reference fallback.
static int creation_attempts;
static int clears;
static bool stencil_set;
static bool renderer_ready;
static IDirect3D9 direct3d;
static IDirect3DDevice9 device;
static IDirect3DSwapChain9 swap_chain;

static HRESULT WINAPI ReadDisplayMode(IDirect3D9* self, UINT adapter, D3DDISPLAYMODE* mode) {
    assert(self == &direct3d && !adapter);
    mode->Format = D3DFMT_X8R8G8B8;
    return D3D_OK;
}

static HRESULT WINAPI CreateDevice(IDirect3D9* self, UINT adapter, D3DDEVTYPE type, HWND window,
                                   DWORD behavior, D3DPRESENT_PARAMETERS* mode,
                                   IDirect3DDevice9** result) {
    assert(self == &direct3d && !adapter && window == g_Application.window);
    assert(mode->Windowed && mode->BackBufferWidth == 640 && mode->BackBufferHeight == 480);
    assert(mode->BackBufferFormat == D3DFMT_X8R8G8B8 && mode->BackBufferCount == 1);
    assert(mode->EnableAutoDepthStencil && mode->AutoDepthStencilFormat == D3DFMT_D24S8);
    assert(mode->PresentationInterval == D3DPRESENT_INTERVAL_ONE);
    assert(mode->Flags == D3DPRESENTFLAG_DISCARD_DEPTHSTENCIL);
    assert(mode->SwapEffect == D3DSWAPEFFECT_DISCARD);
    assert(behavior & D3DCREATE_MULTITHREADED);
    assert(behavior & (creation_attempts == 0 ? D3DCREATE_HARDWARE_VERTEXPROCESSING
                                             : D3DCREATE_SOFTWARE_VERTEXPROCESSING));
    assert(type == (creation_attempts < 2 ? D3DDEVTYPE_HAL : D3DDEVTYPE_REF));
    if (++creation_attempts != 3) {
        return D3DERR_NOTAVAILABLE;
    }
    *result = &device;
    return D3D_OK;
}

static HRESULT WINAPI ReadDeviceCaps(IDirect3DDevice9* self, D3DCAPS9* caps) {
    assert(self == &device && caps == &g_GraphicsDevice.caps);
    caps->MaxTextureWidth = 4096;
    return D3D_OK;
}

static HRESULT WINAPI ReadSwapChain(IDirect3DDevice9* self, UINT index, IDirect3DSwapChain9** out) {
    assert(self == &device && !index);
    *out = &swap_chain;
    return D3D_OK;
}

static HRESULT WINAPI ClearDevice(IDirect3DDevice9* self, DWORD count, const D3DRECT* rects,
                                  DWORD flags, D3DCOLOR color, float depth, DWORD stencil) {
    assert(self == &device && !count && !rects);
    assert(!color && depth == 1.0f && !stencil);
    assert(g_GraphicsDevice.swap_chain == &swap_chain);
    assert(g_GraphicsDevice.caps.MaxTextureWidth == 4096);
    if (clears++ < 2) {
        assert(flags == (D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER));
    } else {
        assert(clears == 3 && stencil_set && flags == D3DCLEAR_STENCIL);
        renderer_ready = true;
    }
    return D3D_OK;
}

static HRESULT WINAPI SetRenderState(IDirect3DDevice9* self, D3DRENDERSTATETYPE state,
                                     DWORD value) {
    assert(self == &device && clears == 2 && !stencil_set);
    assert(state == D3DRS_STENCILMASK && value == 0xff);
    assert(g_Renderer.device == self && g_GraphicsDevice.listeners.size() == 1);
    assert(g_GraphicsDevice.listeners.front() == &g_Renderer);
    stencil_set = true;
    return D3D_OK;
}

static HRESULT WINAPI TestLevel(IDirect3DDevice9* self) {
    assert(self == &device && !resets);
    return D3DERR_DEVICENOTRESET;
}

static HRESULT WINAPI ResetDevice(IDirect3DDevice9* self, D3DPRESENT_PARAMETERS* mode) {
    assert(self == &device && mode == &g_GraphicsDevice.presentation);
    assert(!mode->hDeviceWindow && !g_GraphicsDevice.swap_chain);
    if (!resets) {
        ++resets;
        g_Application.running = false;
        return D3DERR_DEVICELOST;
    }
    assert(mode->Windowed == mode_switches);
    ++mode_switches;
    return D3D_OK;
}

static ULONG WINAPI ReleaseChain(IDirect3DSwapChain9* self) {
    assert(self == &swap_chain && g_GraphicsDevice.listeners.empty());
    if (creation_attempts) {
        assert(++shutdown_step == 6);
    }
    return 0;
}

static ULONG WINAPI ReleaseDevice(IDirect3DDevice9* self) {
    assert(self == &device && !g_GraphicsDevice.swap_chain);
    if (creation_attempts) {
        assert(++shutdown_step == 7);
    }
    return 0;
}

static ULONG WINAPI ReleaseDirect3D(IDirect3D9* self) {
    assert(self == &direct3d && !g_GraphicsDevice.device && !g_GraphicsDevice.swap_chain);
    if (creation_attempts) {
        assert(shutdown_step == 7);
    }
    return 0;
}

extern "C" IDirect3D9* WINAPI Direct3DCreate9(UINT version) {
    assert(version == D3D_SDK_VERSION);
    static IDirect3D9Vtbl api;
    static IDirect3DDevice9Vtbl methods;
    api.Release = ReleaseDirect3D;
    api.GetAdapterDisplayMode = ReadDisplayMode;
    api.CreateDevice = CreateDevice;
    methods.Release = ReleaseDevice;
    methods.TestCooperativeLevel = TestLevel;
    methods.Reset = ResetDevice;
    methods.SetRenderState = SetRenderState;
    methods.GetDeviceCaps = ReadDeviceCaps;
    methods.GetSwapChain = ReadSwapChain;
    methods.Clear = ClearDevice;
    direct3d.lpVtbl = &api;
    device.lpVtbl = &methods;
    return &direct3d;
}

#include "input_startup_checks.h"

IDirectSound8* g_SoundDevice;
IDirectSoundBuffer* g_Primary;
IDirectSound3DListener* g_Listener;
