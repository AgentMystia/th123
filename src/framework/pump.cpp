#include "framework/application.h"
#include "graphics/device.h"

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
