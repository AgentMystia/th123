#include "framework/application.h"
#include "graphics/device.h"
#include "graphics/fade.h"
#include "input/direct_input.h"
#include "input/ime.h"
#include "io/system.h"
#include "sound/direct_sound.h"

// Instantiate the unsigned allocation helper before the button-count allocator.
template unsigned* std::_Allocate(size_t, unsigned*);

void Application::PumpMessages() {
    HANDLE timer = CreateEventA(0, FALSE, FALSE, 0);
    MSG message;
    while (running) {
        if (PeekMessageA(&message, 0, 0, 0, PM_NOREMOVE)) {
            if (!GetMessageA(&message, 0, 0, 0)) {
                break;
            }
            TranslateMessage(&message);
            DispatchMessageA(&message);
        } else {
            if (g_GraphicsDevice.device) {
                g_GraphicsDevice.status = g_GraphicsDevice.device->TestCooperativeLevel();
            }
            if (g_GraphicsDevice.status == D3DERR_DEVICENOTRESET) {
                GraphicsDevice::Reset();
            }
            WaitForSingleObject(timer, 4);
        }
    }
    CloseHandle(timer);
}

DWORD WINAPI Application::UpdateThread(void*) {
    if (SUCCEEDED(CoInitialize(0))) {
        UpdateLoop();
        CoUninitialize();
    }
    return 0;
}

DWORD WINAPI Application::RenderThread(void*) {
    if (SUCCEEDED(CoInitialize(0))) {
        RenderLoop();
        CoUninitialize();
    }
    return 0;
}

DWORD WINAPI Application::LoadSceneThread(void*) {
    if (SUCCEEDED(CoInitialize(0))) {
        g_Application.pending = g_Application.manager->Create(g_Application.requested_id);
        CoUninitialize();
    }
    return 0;
}

DWORD WINAPI Application::DisposalThread(void*) {
    if (SUCCEEDED(CoInitialize(0))) {
        g_Application.disposal_event = CreateEventA(0, FALSE, FALSE, 0);
        while (g_Application.running) {
            WaitForSingleObject(g_Application.disposal_event, INFINITE);
            while (!g_Application.retired.empty()) {
                if (g_Application.retired.front()) {
                    delete g_Application.retired.front();
                    g_Application.retired.front() = 0;
                }
                g_Application.retired.pop_front();
            }
        }
        CoUninitialize();
        CloseHandle(g_Application.disposal_event);
    }
    return 0;
}

void Application::Shutdown() {
    running = false;
    load_thread.Join();
    SetEvent(disposal_event);
    disposal_thread.Join();
    SetEvent(render_event);
    render_thread.Join();
    updates_thread.Join();

    EnterCriticalSection(&scene_lock.section);
    if (current) {
        delete current;
        current = 0;
    }
    if (pending) {
        delete pending;
        pending = 0;
    }
    LeaveCriticalSection(&scene_lock.section);

    // Both interfaces use explicit shutdown and have no virtual destructor.
    manager->Shutdown();
    if (manager) {
        ::operator delete(manager);
        manager = 0;
    }
    if (fade) {
        fade->Shutdown();
        if (fade) {
            ::operator delete(fade);
            fade = 0;
        }
    }
    if (settings.ime) {
        ImmReleaseContext(g_System.window, g_Ime.context);
    }
    ReleaseSoundDevice();
    ShutdownDirectInput();
    GraphicsDevice::Unregister(&g_Renderer);
    GraphicsDevice::Shutdown();
    CoUninitialize();
}
