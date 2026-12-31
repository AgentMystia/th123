#include "framework/application.h"
#include "framework/scene_manager.h"
#include "graphics/fade.h"
#include "io/archive.h"
#include "io/game_config.h"
#include "io/ini.h"

#include <string.h>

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

#ifdef TH123_PREVIEW
int PreviewAction(const char* arguments);
void PreviewShowUsage();
#endif

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR arguments, int show) {
#ifdef TH123_PREVIEW
    const int result = PreviewAction(arguments);
    if (result >= 0) {
        return result;
    }
    const bool loose_mode = (result == -2);
#endif
    HANDLE singleton = CreateMutexA(0, TRUE, "東方非想天則");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        return 1;
    }

    char directory[MAX_PATH + 1];
#ifdef TH123_PREVIEW
    const DWORD length = GetModuleFileNameA(0, directory, MAX_PATH);
    if (!length || length >= MAX_PATH || !strrchr(directory, '\\')) {
        CloseHandle(singleton);
        return 2;
    }
    strrchr(directory, '\\')[1] = 0;
    if (!SetCurrentDirectoryA(directory)) {
        CloseHandle(singleton);
        return 2;
    }
    if (loose_mode) {
        const DWORD attributes = GetFileAttributesA("data");
        if (attributes == INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_DIRECTORY)) {
            MessageBoxA(0, "Loose mode needs a plain data folder beside the EXE.",
                        "TH123 | Missing data", MB_OK | MB_ICONWARNING);
            CloseHandle(singleton);
            return 2;
        }
    } else {
        const DWORD attributes = GetFileAttributesA("th123a.dat");
        if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY)) {
            PreviewShowUsage();
            CloseHandle(singleton);
            return 0;
        }
    }
#else
    GetModuleFileNameA(0, directory, MAX_PATH);
    strrchr(directory, '\\')[1] = 0;
    SetCurrentDirectoryA(directory);
#endif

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
#ifdef TH123_PREVIEW
    if (loose_mode) {
        SetStandalone(true);
        settings.use_converted_assets = false;
    } else {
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
    }
#else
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
#endif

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
