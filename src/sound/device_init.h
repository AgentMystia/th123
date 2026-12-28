#pragma once

#include <windows.h>

enum SoundOption {
    kUse3DListener = 1
};

bool __stdcall InitializeSound(HWND window, DWORD flags);
