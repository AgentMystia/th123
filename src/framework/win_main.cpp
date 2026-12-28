#include "framework/application.h"
#include "framework/scene_manager.h"
#include "graphics/fade.h"
#include "io/game_config.h"
#include "io/ini.h"

#include <string.h>

bool MountArchive(const char* path);

LRESULT CALLBACK WindowProcedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    return g_Application.HandleMessage(window, message, wparam, lparam);
}

// Both calls reuse the same path buffer after inlining in the VC8 build.
static __forceinline bool LoadLegacyArchive(const char* name) {
    char path[MAX_PATH];
    g_Ini.ReadString("th105path", "path", path, MAX_PATH);
    strcat_s(path, MAX_PATH, name);
    return MountArchive(path);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show) {
    HANDLE singleton = CreateMutexA(0, TRUE, "東方非想天則");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        return 1;
    }

    char directory[MAX_PATH + 1];
    GetModuleFileNameA(0, directory, MAX_PATH);
    strrchr(directory, '\\')[1] = 0;
    SetCurrentDirectoryA(directory);

    // Include the original border, edge and caption measurements.
    int width = GetSystemMetrics(SM_CXEDGE) + GetSystemMetrics(SM_CXDLGFRAME)
              + GetSystemMetrics(SM_CXBORDER) + 640;
    int height = GetSystemMetrics(SM_CYEDGE) + GetSystemMetrics(SM_CYDLGFRAME)
               + GetSystemMetrics(SM_CYBORDER) + GetSystemMetrics(SM_CYCAPTION) + 480;
    const char* class_name = "th123_110a";
    WNDCLASSEXA wc;
    wc.cbSize = sizeof(wc);
    wc.hInstance = instance;
    wc.lpszClassName = class_name;
    wc.lpfnWndProc = WindowProcedure;
    wc.style = 0;
    wc.hIcon = LoadIconA(instance, "IDI_ICON");
    wc.hIconSm = static_cast<HICON>(LoadImageA(instance, MAKEINTRESOURCEA(112),
                                               IMAGE_ICON, 16, 16, 0));
    wc.hCursor = LoadCursorA(0, IDC_ARROW);
    wc.lpszMenuName = 0;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    if (!RegisterClassExA(&wc)) {
        return 0;
    }

    char title[MAX_PATH];
    wsprintfA(title, "%s", "東方非想天則 ～ 超弩級ギニョルの謎を追え Ver1.10a");
    HWND window = CreateWindowExA(WS_EX_APPWINDOW, class_name, title,
                                   WS_CAPTION | WS_MINIMIZEBOX | WS_SYSMENU,
                                   CW_USEDEFAULT, CW_USEDEFAULT, width, height,
                                   0, 0, instance, 0);
    if (!window) {
        return 0;
    }
    ShowWindow(window, show);
    UpdateWindow(window);

    ApplicationSettings settings;
    settings.window = window;
    settings.instance = instance;
    settings.manager = new CSceneManager;
    settings.fade = new CFade;
    settings.threaded_drawing = false;
    settings.ime = true;
    SetStandalone(false);
    settings.use_converted_assets = true;

    // Legacy data is optional. Try the two files in their original order.
    if (!g_Ini.Open("configex123.ini") || !LoadLegacyArchive("/th105b.dat") ||
        !LoadLegacyArchive("/th105a.dat")) {
        SetStandalone(true);
    }
    MountArchive("th123a.dat");
    MountArchive("th123b.dat");
    MountArchive("th123c.dat");

    if (g_Application.Initialize(settings)) {
        g_Application.PumpMessages();
    } else {
        MessageBoxA(window, "初期化失敗", "Error", MB_OK);
    }
    ShowWindow(window, SW_HIDE);
    g_Application.Shutdown();
    CloseHandle(singleton);
    return 0;
}
