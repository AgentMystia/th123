#include "framework/application.h"
#include "framework/asset_mode.h"
#include "core/random.h"
#include "graphics/device.h"
#include "graphics/fade.h"
#include "input/direct_input.h"
#include "input/ime.h"
#include "io/system.h"
#include "sound/device_init.h"

#include <mmsystem.h>
#include <string.h>

void CSystem::Initialize(HWND window, HINSTANCE instance) {
    this->window = window;
    this->instance = instance;
    char path[MAX_PATH];
    GetModuleFileNameA(0, path, MAX_PATH);
    char* end = strrchr(path, '/');
    if (!end) {
        end = strrchr(path, '\\');
    }
    end[1] = 0;
    strcpy_s(app_directory, MAX_PATH, path);
}

static void ApplySettings(Application& app, bool& use_converted_assets,
                          const ApplicationSettings& options) {
    app.settings = options;
    app.window = app.settings.window;
    app.instance = app.settings.instance;
    use_converted_assets = app.settings.use_converted_assets != 0;
    app.manager = app.settings.manager;
    app.fade = app.settings.fade;
}

bool Application::Initialize(const ApplicationSettings& options) {
    ApplySettings(*this, g_AssetMode.use_converted, options);
    timeBeginPeriod(1);
    // The private DirectSound call relies on the caller's eight-byte alignment.
    const __declspec(align(8)) DWORD seed = timeGetTime();
    SeedRandom(seed);
    if (FAILED(CoInitialize(0))) {
        return false;
    }
    g_System.Initialize(window, instance);
    if (!settings.show_cursor) {
        ShowCursor(FALSE);
    }
    running = true;
    if (settings.graphics) {
        if (!g_GraphicsDevice.Initialize(window, settings.width, settings.height,
                                         settings.threaded_drawing)) {
            return false;
        }
        render_thread.Launch(RenderThread, 0);
        SetThreadPriority(render_thread.handle, THREAD_PRIORITY_IDLE);
        CRenderer::Initialize();
    }
    if (settings.input) {
        if (!InitializeDirectInput(window, instance) || !InitializeKeyboard() ||
            !InitializeGamepads()) {
            return false;
        }
        InitializeMouse();
    }
    if (settings.sound && !InitializeSound(window, settings.sound_flags)) {
        return false;
    }
    if (settings.ime) {
        InitializeIme();
    }

    previous_time = timeGetTime();
    manager->Initialize();
    if (fade) {
        fade->Initialize();
    }
    requested_id = settings.first_scene;
    pending = 0;
    current = 0;
    current_id = -1;
    pending = manager->Create(requested_id);

    disposal_thread.Launch(DisposalThread, 0);
    SetThreadPriority(disposal_thread.handle, THREAD_PRIORITY_IDLE);
    updates_thread.Launch(UpdateThread, 0);
    return true;
}
