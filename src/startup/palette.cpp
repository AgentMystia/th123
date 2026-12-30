#include "texture/palette.h"

// The eight bytes of the empty palette are present in the original file.
// VC8 otherwise reserves this object in uninitialized storage.
#pragma section(".data$palette", read, write)
__declspec(allocate(".data$palette")) Palette g_Palette;
