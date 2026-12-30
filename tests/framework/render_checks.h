#pragma once

#include "framework/application.h"
#include "graphics/renderer.h"

#include <assert.h>

static int presentation_attempts;
static int busy_attempts;

static HRESULT WINAPI PresentFrame(IDirect3DSwapChain9* self, const RECT* source,
                                   const RECT* target, HWND window, const RGNDATA* dirty,
                                   DWORD flags) {
    assert(self == &swap_chain && !source && !target && !window && !dirty);
    assert(flags == D3DPRESENT_DONOTWAIT);
    if (++presentation_attempts <= busy_attempts) {
        return D3DERR_WASSTILLDRAWING;
    }
    Application& app = g_Application;
    if (!app.settings.threaded_drawing) {
        // End the retry loop as soon as the frame is accepted.
        app.running = false;
        assert(SetEvent(app.render_event));
    }
    return D3D_OK;
}

static void WaitForEventHandle(HANDLE* slot) {
    DWORD start = GetTickCount();
    while (!InterlockedCompareExchangePointer(slot, 0, 0)) {
        assert(GetTickCount() - start < 5000);
        Sleep(1);
    }
}

class RenderProbe : public IScene {
public:
    virtual int Update() { return 0; }
    virtual bool Draw() {
        g_Application.running = false;
        return ready;
    }
    bool ready;
};

static void CheckRendering() {
    Application& app = g_Application;
    static IDirect3DSwapChain9Vtbl methods;
    methods.Present = PresentFrame;
    methods.Release = ReleaseChain;
    swap_chain.lpVtbl = &methods;
    g_GraphicsDevice.swap_chain = &swap_chain;

    // A scene can decline a frame before any swap-chain call is made.
    RenderProbe probe;
    app.settings.threaded_drawing = true;
    app.current = &probe;
    app.running = true;
    g_Renderer.present_pending = true;
    probe.ready = false;
    assert(!Application::RenderThread(0));
    assert(!presentation_attempts && !app.draws && g_Renderer.present_pending);
    app.running = true;
    probe.ready = true;
    assert(!Application::RenderThread(0));
    assert(presentation_attempts == 1 && app.draws == 1 && !g_Renderer.present_pending);

    // The update thread has submitted a frame. Signal the real render worker
    // and simulate a busy swap chain on its first two attempts.
    app.current = 0;
    app.render_event = 0;
    app.settings.threaded_drawing = false;
    app.running = true;
    g_Renderer.present_pending = true;
    presentation_attempts = 0;
    busy_attempts = 2;
    HANDLE worker = app.render_thread.Launch(Application::RenderThread, 0);
    assert(worker);
    WaitForEventHandle(&app.render_event);
    assert(SetEvent(app.render_event));
    assert(WaitForSingleObject(worker, 5000) == WAIT_OBJECT_0);
    app.render_thread.Join();
    app.render_event = 0;
    assert(presentation_attempts == 3 && app.delayed_draws == 1);
    assert(!g_Renderer.present_pending && !app.running);
}
