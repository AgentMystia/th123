#include "graphics/device.h"

#include <string.h>

bool GraphicsDevice::Initialize(HWND window, int width, int height, bool synchronize) {
    // Keep the original sixteen-byte alignment of the device setup frame.
    const __declspec(align(16)) LONG style = GetWindowLongA(window, GWL_STYLE);
    window_style = style;
    direct3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (!direct3d) {
        MessageBoxA(0, "D3Dオブジェクトの作成に失敗", "DirectX-Error", MB_OK);
        return false;
    }
    if (FAILED(direct3d->GetAdapterDisplayMode(0, &display_mode))) {
        MessageBoxA(0, "ディスプレイモードの取得に失敗", "DirectX-Error", MB_OK);
        return false;
    }

    D3DPRESENT_PARAMETERS& mode = presentation;
    memset(&mode, 0, sizeof(mode));
    if (width > 0 && height > 0) {
        mode.BackBufferWidth = width;
        mode.BackBufferHeight = height;
    } else {
        WINDOWINFO info = {};
        GetWindowInfo(window, &info);
        mode.BackBufferWidth = info.rcClient.right - info.rcClient.left;
        mode.BackBufferHeight = info.rcClient.bottom - info.rcClient.top;
    }
    mode.BackBufferFormat = display_mode.Format;
    mode.BackBufferCount = 1;
    mode.MultiSampleType = D3DMULTISAMPLE_NONE;
    mode.SwapEffect = D3DSWAPEFFECT_DISCARD;
    mode.hDeviceWindow = window;
    mode.Windowed = TRUE;
    mode.EnableAutoDepthStencil = TRUE;
    mode.AutoDepthStencilFormat = D3DFMT_D24S8;
    mode.Flags = D3DPRESENTFLAG_DISCARD_DEPTHSTENCIL;
    mode.FullScreen_RefreshRateInHz = 0;
    mode.PresentationInterval = synchronize ? D3DPRESENT_INTERVAL_ONE
                                            : D3DPRESENT_INTERVAL_IMMEDIATE;

    // Keep the fallback order. Use software vertex processing before the reference driver.
    if (FAILED(direct3d->CreateDevice(0, D3DDEVTYPE_HAL, window,
            D3DCREATE_MULTITHREADED | D3DCREATE_HARDWARE_VERTEXPROCESSING, &mode, &device))
        && FAILED(direct3d->CreateDevice(0, D3DDEVTYPE_HAL, window,
            D3DCREATE_MULTITHREADED | D3DCREATE_SOFTWARE_VERTEXPROCESSING, &mode, &device))
        && FAILED(direct3d->CreateDevice(0, D3DDEVTYPE_REF, window,
            D3DCREATE_MULTITHREADED | D3DCREATE_SOFTWARE_VERTEXPROCESSING, &mode, &device))) {
        MessageBoxA(0, "D3Dデバイスの作成に失敗", "DirectX-Error", MB_OK);
        return false;
    }

    memset(&caps, 0, sizeof(caps));
    device->GetDeviceCaps(&caps);
    device->GetSwapChain(0, &swap_chain);
    device->Clear(0, 0, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0, 1.0f, 0);
    return true;
}
