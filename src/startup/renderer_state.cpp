#include "graphics/renderer.h"

CRenderer g_Renderer;

// Keep the one-level default after the renderer. Otherwise VC8 groups
// this integer with its own message pointer before the renderer's vtable.
#pragma data_seg(push, ".data$mip")
int g_MipLevels = 1;
#pragma data_seg(pop)

int g_BaseMip;
