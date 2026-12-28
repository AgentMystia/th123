#pragma once

#include "framework/asset_mode.h"

#include <assert.h>
#include <string.h>

// The startup path uses ordinary application callbacks with a recording D3D
// device. Refuse both hardware modes to exercise the reference fallback.
static int creation_attempts;
static bool cleared;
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
    assert(flags == (D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER));
    cleared = true;
    return D3D_OK;
}

extern "C" IDirect3D9* WINAPI Direct3DCreate9(UINT version) {
    assert(version == D3D_SDK_VERSION);
    static IDirect3D9Vtbl api;
    static IDirect3DDevice9Vtbl methods;
    api.GetAdapterDisplayMode = ReadDisplayMode;
    api.CreateDevice = CreateDevice;
    methods.GetDeviceCaps = ReadDeviceCaps;
    methods.GetSwapChain = ReadSwapChain;
    methods.Clear = ClearDevice;
    direct3d.lpVtbl = &api;
    device.lpVtbl = &methods;
    return &direct3d;
}

bool CRenderer::Initialize() {
    assert(cleared && g_GraphicsDevice.swap_chain == &swap_chain);
    assert(g_GraphicsDevice.caps.MaxTextureWidth == 4096);
    renderer_ready = true;
    return true;
}

static int input_step;

bool __stdcall InitializeDirectInput(HWND window, HINSTANCE instance) {
    assert(window == g_Application.window && instance == g_Application.instance);
    assert(renderer_ready && ++input_step == 1);
    return true;
}
bool InitializeKeyboard() { return ++input_step == 2; }
bool InitializeGamepads() { return ++input_step == 3; }
bool InitializeMouse() {
    assert(++input_step == 4);
    // The optional mouse is allowed to fail.
    return false;
}

IDirectSound8* g_SoundDevice;
IDirectSoundBuffer* g_Primary;
IDirectSound3DListener* g_Listener;

void InitializeIme() { assert(++input_step == 5); }

// These tests present a completed frame without submitting textured geometry.
void CTextureManager::Bind(TextureHandle, unsigned int) { assert(false); }
