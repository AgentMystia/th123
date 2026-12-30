#include "io/system.h"

#include <string.h>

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
