#include "framework/application.h"
#include "graphics/device.h"
#include "input/ime_messages.h"

LRESULT __stdcall Application::HandleMessage(HWND window, UINT message,
                                              WPARAM wparam, LPARAM lparam) {
    if (settings.ime && HandleImeMessage(window, message, wparam, lparam)) {
        return 0;
    }
    switch (message) {
    case WM_CREATE:
    case WM_QUIT:
    case WM_SYSKEYUP:
    case WM_IME_NOTIFY:
        return 0;
    case WM_DESTROY:
        g_Application.running = false;
        PostQuitMessage(0);
        return 0;
    case WM_SYSKEYDOWN:
        switch (wparam) {
        case VK_RETURN:
            SetWindowed(!g_GraphicsDevice.presentation.Windowed);
            return 0;
        case VK_F4:
            return DefWindowProcA(window, message, wparam, lparam);
        default:
            return 0;
        }
    case WM_SYSCOMMAND:
        switch (wparam) {
        case SC_SCREENSAVE:
        case SC_MONITORPOWER:
            return 1;
        default:
            return DefWindowProcA(window, message, wparam, lparam);
        }
    default:
        return DefWindowProcA(window, message, wparam, lparam);
    }
}

bool Application::SetWindowed(bool windowed) {
    bool was_fullscreen = !g_GraphicsDevice.presentation.Windowed;
    if (!windowed) {
        if (was_fullscreen) {
            return false;
        }
    } else if (!was_fullscreen) {
        return false;
    }

    EnterCriticalSection(&scene_lock.section);
    GraphicsDevice::ToggleFullscreen();
    LeaveCriticalSection(&scene_lock.section);

    if (settings.show_cursor) {
        if (!was_fullscreen && !g_GraphicsDevice.presentation.Windowed) {
            ShowCursor(FALSE);
            return false;
        } else if (was_fullscreen && g_GraphicsDevice.presentation.Windowed) {
            ShowCursor(TRUE);
            return true;
        }
    }
    return !was_fullscreen;
}
