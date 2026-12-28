#include "io/system.h"
#include "io/text.h"

#include <stdlib.h>
#include <string.h>

CSystem g_System;

void CSystem::SplitPath(const char* path, char* directory, char* filename) const {
    char extension[_MAX_EXT];
    if (filename) {
        _splitpath_s(path, 0, 0, directory, _MAX_PATH, filename, _MAX_PATH, extension, _MAX_EXT);
        strcat_s(filename, _MAX_PATH, extension);
    } else {
        _splitpath_s(path, 0, 0, directory, _MAX_PATH, 0, 0, extension, _MAX_EXT);
    }
}

void CSystem::ReadClipboardText(char* buffer, size_t capacity) const {
    if (!buffer || !capacity) {
        return;
    }

    OpenClipboard(0);
    HANDLE data = GetClipboardData(CF_TEXT);
    if (data) {
        const char* text = static_cast<const char*>(GlobalLock(data));
        strncpy_s(buffer, capacity, text, capacity - 1);
        GlobalUnlock(data);
    } else {
        *buffer = '\0';
    }
    CloseClipboard();
}

bool CSystem::IsSjisLeadByte(unsigned char value) const {
    return ::IsSjisLeadByte(value);
}
