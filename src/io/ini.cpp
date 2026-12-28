#include "io/ini.h"

#include <string.h>

IniFile g_Ini;

bool IniFile::Open(const char* filename) {
    GetCurrentDirectoryA(MAX_PATH, path);
    strcat_s(path, MAX_PATH, "/");
    strcat_s(path, MAX_PATH, filename);
    DWORD attributes = GetFileAttributesA(path);
    if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY)) {
        return false;
    }
    return true;
}

int IniFile::ReadInt(const char* section, const char* key) const {
    return GetPrivateProfileIntA(section, key, -1, path);
}

DWORD IniFile::ReadString(const char* section, const char* key, char* result, DWORD size) const {
    return GetPrivateProfileStringA(section, key, "", result, size, path);
}
