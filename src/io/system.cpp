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

bool CSystem::IsSjisLeadByte(unsigned char value) const {
    return ::IsSjisLeadByte(value);
}
