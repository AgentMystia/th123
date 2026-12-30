#pragma once

#include "layout.h"

#include <windows.h>
#include <string.h>

class CSystem {
public:
    CSystem() { strcpy_s(app_directory, MAX_PATH, ""); }
    ~CSystem() {}

    void Initialize(HWND window, HINSTANCE instance);

    // Use the game's wider lead-byte range when truncating Japanese filenames.
    bool IsSjisLeadByte(unsigned char value) const;
    void ReadClipboardText(char* buffer, size_t capacity) const;

    // Drop the drive and keep the extension. Each supplied output holds MAX_PATH bytes.
    void SplitPath(const char* path, char* directory, char* filename) const;

    char app_directory[MAX_PATH];
    HWND window;
    HINSTANCE instance;
};

TH123_OFFSET(CSystem, window, 0x104);
TH123_OFFSET(CSystem, instance, 0x108);

extern CSystem g_System;
