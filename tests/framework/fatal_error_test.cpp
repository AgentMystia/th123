#include "framework/fatal_error.h"

#include <windows.h>
#include <cassert>
#include <cstring>

static BOOL CALLBACK DismissDialog(HWND window, LPARAM) {
    char text[64];
    if (GetClassNameA(window, text, sizeof(text)) && !std::strcmp(text, "#32770")) {
        GetWindowTextA(window, text, sizeof(text));
        assert(!std::strcmp(text, "Fixture caption"));
        assert(GetDlgItem(window, IDOK));
        PostMessageA(window, WM_COMMAND, IDOK, 0);
        return FALSE;
    }
    return TRUE;
}

// MessageBox pumps this thread's messages on a desktop. A headless Wine run
// can return immediately instead. Both paths must still throw the same value.
static void CALLBACK OnTimer(HWND, UINT, UINT_PTR, DWORD) {
    EnumThreadWindows(GetCurrentThreadId(), DismissDialog, 0);
}

int main() {
    UINT_PTR timer = SetTimer(0, 0, 10, OnTimer);
    assert(timer);
    try {
        ReportFatalError("Synthetic message", "Fixture caption");
        assert(false);
    } catch (int error) {
        assert(error == 0);
    }
    KillTimer(0, timer);
}
