#pragma once

#include "graphics/device.h"

// Isolated fixtures supply their own COM objects and control when they are
// detached. Only application_test links the process-wide device lifetime.
GraphicsDevice::GraphicsDevice() {}
GraphicsDevice::~GraphicsDevice() {}

GraphicsDevice g_GraphicsDevice;
