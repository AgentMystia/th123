#include "graphics/renderer.h"

CRenderer g_Renderer;

// These two mipmap defaults follow the renderer in the original data.
// Keep them together so VC8 emits the zero base level in the file too.
#pragma data_seg(push, ".data$mip")
int g_MipLevels = 1;
int g_BaseMip = 0;
#pragma data_seg(pop)
