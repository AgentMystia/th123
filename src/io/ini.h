#pragma once

#include "layout.h"

#include <windows.h>

// Private profile API calls use an absolute path rooted at the working directory.
class IniFile {
public:
    bool Open(const char* filename);
    int ReadInt(const char* section, const char* key) const;
    DWORD ReadString(const char* section, const char* key, char* result, DWORD size) const;

    char path[MAX_PATH];
};

TH123_SIZE(IniFile, 0x104);

extern IniFile g_Ini;
