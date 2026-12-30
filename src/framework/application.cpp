#include "framework/application.h"
#include "graphics/design.h"
#include "graphics/device.h"
#include "graphics/fade.h"
#include "input/direct_input.h"
#include "input/ime.h"
#include "io/system.h"
#include "sound/direct_sound.h"

// Instantiate the first copies used by the joint VC8 optimizer. Device-state
// insertion expands the checked copy, but leaves the backward move out of line.
template __forceinline DIJOYSTATE* std::_Allocate(size_t, DIJOYSTATE*);
template __forceinline IDirectInputDevice8A** std::_Allocate(size_t, IDirectInputDevice8A**);
template __forceinline DIJOYSTATE* std::_Copy_backward_opt(
    DIJOYSTATE*, DIJOYSTATE*, DIJOYSTATE*, std::random_access_iterator_tag,
    std::_Nonscalar_ptr_iterator_tag, std::_Range_checked_iterator_tag);

// The image-only group controls left rotation at its point of use. In the
// combined group VC8 leaves both rotations separate without that annotation.
typedef CDesignBase::Index::_Mybase DesignTree;
struct DesignNodeTraits : DesignTree { typedef _Nodeptr Pointer; };
template void DesignTree::_Lrotate(DesignTree::_Nodeptr);
template __forceinline DesignNodeTraits::Pointer std::_Allocate(size_t, DesignNodeTraits::Pointer);

// The global weather table allocates its sentinel directly in _Buynode.
struct WeatherNodeTraits : std::map<int, int>::_Mybase { typedef _Nodeptr Pointer; };
template __forceinline WeatherNodeTraits::Pointer std::_Allocate(size_t, WeatherNodeTraits::Pointer);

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
