#pragma once

#include "graphics/device.h"
#include "graphics/renderer.h"

// A busy swap chain leaves the flag set for the render thread to retry.
static __forceinline bool PresentPendingFrame() {
    if (!g_Renderer.present_pending) {
        return false;
    }
    if (TryEnterCriticalSection(&g_GraphicsDevice.lock.section) <= 0) {
        return false;
    }
    if (g_GraphicsDevice.swap_chain->Present(0, 0, 0, 0, D3DPRESENT_DONOTWAIT) != D3D_OK) {
        LeaveCriticalSection(&g_GraphicsDevice.lock.section);
        return false;
    }
    g_Renderer.present_pending = false;
    LeaveCriticalSection(&g_GraphicsDevice.lock.section);
    return true;
}
