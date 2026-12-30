#include "graphics/base_effect.h"
#include "graphics/device.h"

#pragma warning(push)
#pragma warning(disable: 4819)
#include <d3dx9.h>
#pragma warning(pop)

#include <algorithm>

template<class T>
static __forceinline void ReleaseInterface(T*& object) {
    if (object) {
        object->Release();
        object = 0;
    }
}

bool CRenderer::Initialize() {
    g_Renderer.device = g_GraphicsDevice.device;
    g_GraphicsDevice.Register(&g_Renderer);
    g_Renderer.clear_color = 0;
    g_Renderer.present_pending = false;
    g_Renderer.unknown_2c = 0;
    g_GraphicsDevice.device->Clear(0, 0, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0, 1.0f, 0);
    g_Renderer.device->SetRenderState(D3DRS_STENCILMASK, 0xff);
    g_Renderer.device->Clear(0, 0, D3DCLEAR_STENCIL, 0, 1.0f, 0);
    return true;
}

void GraphicsDevice::Register(IRestore* listener) {
    EnterCriticalSection(&lock.section);
    Listeners::iterator it = std::find(listeners.begin(), listeners.end(), listener);
    if (it == listeners.end()) {
        listeners.push_back(listener);
    }
    LeaveCriticalSection(&lock.section);
}

// Keep the checked list erase as a separate call in the LTCG group.
template __declspec(noinline) GraphicsDevice::Listeners::iterator
std::list<IRestore*>::erase(GraphicsDevice::Listeners::iterator);

__declspec(noinline) void __stdcall GraphicsDevice::Unregister(IRestore* listener) {
    GraphicsDevice& graphics = g_GraphicsDevice;
    EnterCriticalSection(&graphics.lock.section);
    Listeners& listeners = graphics.listeners;
    __declspec(align(8)) Listeners::iterator it =
        std::find(listeners.begin(), listeners.end(), listener);
    if (it != listeners.end()) {
        listeners.erase(it);
    }
    LeaveCriticalSection(&graphics.lock.section);
}

bool GraphicsDevice::Reset() {
    GraphicsDevice& graphics = g_GraphicsDevice;
    if (!graphics.direct3d || !graphics.device || graphics.status == D3DERR_DEVICELOST) {
        return false;
    }
    if (graphics.presentation.Windowed) {
        graphics.presentation.BackBufferFormat = graphics.display_mode.Format;
    } else {
        graphics.presentation.BackBufferFormat = D3DFMT_X8R8G8B8;
    }

    EnterCriticalSection(&graphics.lock.section);
    for (Listeners::iterator it = graphics.listeners.begin();
         it != graphics.listeners.end(); ++it) {
        (*it)->OnDeviceLost();
    }
    ReleaseInterface(graphics.swap_chain);
    // Failed resets leave the swap chain released and listeners in the lost state.
    if (FAILED(graphics.device->Reset(&graphics.presentation))) {
        LeaveCriticalSection(&graphics.lock.section);
        return false;
    }

    graphics.device->GetSwapChain(0, &graphics.swap_chain);
    for (Listeners::iterator it = graphics.listeners.begin();
         it != graphics.listeners.end(); ++it) {
        (*it)->OnDeviceReset();
    }
    LeaveCriticalSection(&graphics.lock.section);
    return true;
}

static int FrameWidth() {
    return GetSystemMetrics(SM_CXBORDER) + GetSystemMetrics(SM_CXDLGFRAME)
         + GetSystemMetrics(SM_CXEDGE);
}

static int FrameHeight() {
    return GetSystemMetrics(SM_CYBORDER) + GetSystemMetrics(SM_CYDLGFRAME)
         + GetSystemMetrics(SM_CYEDGE);
}

static __forceinline void PositionWindow(D3DPRESENT_PARAMETERS& params, bool windowed) {
    int width = GetSystemMetrics(SM_CXBORDER) + GetSystemMetrics(SM_CXDLGFRAME)
              + GetSystemMetrics(SM_CXEDGE) + params.BackBufferWidth;
    int height = GetSystemMetrics(SM_CYCAPTION) + GetSystemMetrics(SM_CYBORDER)
               + GetSystemMetrics(SM_CYDLGFRAME) + GetSystemMetrics(SM_CYEDGE)
               + params.BackBufferHeight;
    if (windowed) {
        int x = (GetSystemMetrics(SM_CXSCREEN) - width) / 2;
        int y = (GetSystemMetrics(SM_CYSCREEN) - height) / 2;
        SetWindowPos(params.hDeviceWindow, HWND_NOTOPMOST, x, y, width, height, SWP_FRAMECHANGED);
    } else {
        int x = -(FrameWidth() / 2);
        int border = FrameHeight() / 2;
        int y = -(border + GetSystemMetrics(SM_CYCAPTION));
        SetWindowPos(params.hDeviceWindow, 0, x, y, 0, 0, SWP_FRAMECHANGED | SWP_NOSIZE);
    }
}

void GraphicsDevice::ToggleFullscreen() {
    D3DPRESENT_PARAMETERS& params = g_GraphicsDevice.presentation;
    params.Windowed = !params.Windowed;
    if (!GraphicsDevice::Reset()) {
        params.Windowed = !params.Windowed;
        return;
    }
    if (params.Windowed) {
        PositionWindow(params, true);
    } else {
        PositionWindow(params, false);
    }
}

void GraphicsDevice::Shutdown() {
    ReleaseInterface(g_GraphicsDevice.swap_chain);
    ReleaseInterface(g_GraphicsDevice.device);
    ReleaseInterface(g_GraphicsDevice.direct3d);
}

CBaseEffect::CBaseEffect() : effect(0) {}

CBaseEffect::~CBaseEffect() {
    if (effect) {
        effect->Release();
        effect = 0;
    }
}

bool CBaseEffect::Create(const void* source, unsigned int size) {
    if (effect) {
        return false;
    }
    g_GraphicsDevice.Register(this);
    return D3DXCreateEffect(g_GraphicsDevice.device, source, size, 0, 0, 0, 0, &effect, 0)
        == D3D_OK;
}

void CBaseEffect::Release() {
    GraphicsDevice::Unregister(this);
    ReleaseInterface(effect);
}

void CBaseEffect::OnDeviceLost() {
    if (effect) {
        effect->OnLostDevice();
    }
}

void CBaseEffect::OnDeviceReset() {
    if (effect) {
        effect->OnResetDevice();
    }
}
