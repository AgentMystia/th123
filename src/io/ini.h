#pragma once

#include "layout.h"

#include <windows.h>
#include <string.h>

// Private profile API calls use an absolute path rooted at the working directory.
class IniFile {
public:
    IniFile() { strcpy_s(path, MAX_PATH, ""); }
    ~IniFile() {}

    bool Open(const char* filename);
    int ReadInt(const char* section, const char* key) const;
    DWORD ReadString(const char* section, const char* key, char* result, DWORD size) const;

    char path[MAX_PATH];
};

TH123_SIZE(IniFile, 0x104);

extern IniFile g_Ini;
