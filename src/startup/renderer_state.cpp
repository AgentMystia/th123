// Keep VC8's allocation message pointer and the renderer in one input
// section, directly before the mipmap defaults and the palette.
#pragma data_seg(push, ".data$graphics")
#include "graphics/renderer.h"
#pragma data_seg(pop)

__declspec(allocate(".data$graphics")) CRenderer g_Renderer;

// These two mipmap defaults follow the renderer in the original data.
// Keep them together so VC8 emits the zero base level in the file too.
#pragma data_seg(push, ".data$mip")
int g_MipLevels = 1;
int g_BaseMip = 0;
#pragma data_seg(pop)
