// Exercise the Windows CRT start path without opening a window.
#include <assert.h>
#include <windows.h>

extern "C" IMAGE_DOS_HEADER __ImageBase;

static HMODULE initialized;

struct StartupProbe {
    StartupProbe() {
        initialized = GetModuleHandleA(NULL);
    }
};

static StartupProbe probe;

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR, int) {
    assert(instance && !previous);
    assert(instance == initialized);
    assert(instance == reinterpret_cast<HINSTANCE>(&__ImageBase));
    return 0;
}
