#include "graphics/renderer.h"

CRenderer g_Renderer;

// Create a single level by default and keep the original base resolution.
int g_MipLevels = 1;
int g_BaseMip;
