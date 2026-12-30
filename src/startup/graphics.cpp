// Construct the graphics device after the system, input and INI globals.
#pragma init_seg(".CRT$XCV")

#include "graphics/device.h"

// The device, application and frame timer use the same list cleanup routine.
template __declspec(noinline) void GraphicsDevice::Listeners::_Tidy();

GraphicsDevice g_GraphicsDevice;

GraphicsDevice::GraphicsDevice() {
    direct3d = 0;
    device = 0;
    swap_chain = 0;
    unknown_1a8 = 0;
}

GraphicsDevice::~GraphicsDevice() {
    Shutdown();
}
