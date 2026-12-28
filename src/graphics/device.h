#pragma once

#include "core/critical_section.h"

#pragma warning(push)
#pragma warning(disable: 4819)
#include <d3d9.h>
#pragma warning(pop)

#include <list>

struct IRestore;

struct GraphicsDevice {
    typedef std::list<IRestore*> Listeners;

    GraphicsDevice();
    ~GraphicsDevice();

    // These operations act on the process-wide graphics device.
    static bool Reset();
    static void ToggleFullscreen();
    static void Shutdown();
    static void __stdcall Unregister(IRestore* listener);

    CCriticalSection lock;
    IDirect3D9* direct3d;
    IDirect3DDevice9* device;
    IDirect3DSwapChain9* swap_chain;
    D3DCAPS9 caps;
    D3DPRESENT_PARAMETERS presentation;
    D3DDISPLAYMODE display_mode;
    LONG window_style;
    HRESULT status;
    DWORD unknown_1a8;
    Listeners listeners;

private:
    // Called with a private register convention by the startup group.
    friend class Application;
    bool Initialize(HWND window, int width, int height, bool synchronize);

    // The optimizer shares this helper between renderer and effect setup.
    friend class CRenderer;
    friend class CBaseEffect;
    void Register(IRestore* listener);
};

TH123_SIZE(GraphicsDevice, 0x1b8);
TH123_OFFSET(GraphicsDevice, device, 0x20);
TH123_OFFSET(GraphicsDevice, swap_chain, 0x24);
TH123_OFFSET(GraphicsDevice, caps, 0x28);
TH123_OFFSET(GraphicsDevice, presentation, 0x158);
TH123_OFFSET(GraphicsDevice, display_mode, 0x190);
TH123_OFFSET(GraphicsDevice, window_style, 0x1a0);
TH123_OFFSET(GraphicsDevice, status, 0x1a4);
TH123_OFFSET(GraphicsDevice, listeners, 0x1ac);

extern GraphicsDevice g_GraphicsDevice;
