#define CINTERFACE

#include "framework/application.h"
#include "graphics/device.h"
#include "graphics/fade.h"
#include "input/direct_input.h"
#include "input/ime.h"
#include "io/system.h"
#include "sound/direct_sound.h"
#include "texture/palette.h"
#include "message_checks.h"
#include "timer_checks.h"

#include <assert.h>

CSystem g_System;
CRenderer g_Renderer;

#include "startup_checks.h"
#include "render_checks.h"

static int resets;
static int update_calls;
static int destroyed;
static int shutdown_step;

void CRenderer::OnDeviceLost() {}
void CRenderer::OnDeviceReset() {}
void Application::UpdateLoop() { ++update_calls; }

bool GraphicsDevice::Reset() {
    ++resets;
    g_Application.running = false;
    return true;
}

struct Scene : IScene {
    virtual ~Scene() {
        ++destroyed;
        g_Application.running = false;
    }
    virtual int Update() { return 0; }
    virtual bool Draw() { return true; }
};

struct Manager : ISceneManager {
    virtual void Initialize() {
        assert(input_step == 5 && g_AssetMode.use_converted);
    }
    virtual void Shutdown() {
        assert(destroyed == 4 && !g_Application.current && !g_Application.pending);
        assert(++shutdown_step == 1);
    }
    virtual void Update() {}
    virtual bool Draw() { return true; }
    virtual IScene* Create(int id) {
        assert(id == 7);
        return new Scene;
    }
};

struct Fade : IFade {
    virtual bool Initialize() { return true; }
    virtual void Shutdown() { assert(++shutdown_step == 2); }
    virtual bool Update() { return false; }
    virtual bool FadeOut() { return false; }
    virtual bool Draw() { return true; }
};

extern "C" BOOL WINAPI ImmReleaseContext(HWND window, HIMC context) {
    assert(window == g_System.window && context == g_Ime.context);
    assert(++shutdown_step == 3);
    return TRUE;
}

void ReleaseSoundDevice() { assert(++shutdown_step == 4); }

static ULONG STDMETHODCALLTYPE ReleaseInput(IDirectInput8A* input) {
    assert(g_DirectInput.input == input && ++shutdown_step == 5);
    assert(released_pads == 2 && g_DirectInput.pads.empty());
    return 0;
}

void __stdcall GraphicsDevice::Unregister(IRestore* listener) {
    assert(listener == &g_Renderer && ++shutdown_step == 6);
}
void GraphicsDevice::Shutdown() {
    // Application shutdown is followed by the global device destructor.
    assert(shutdown_step == 6 || shutdown_step == 7);
    ++shutdown_step;
}

static void CheckDisposal() {
    Application& app = g_Application;
    app.running = true;
    app.retired.push_back(new Scene);
    app.retired.push_back(0);
    app.retired.push_back(new Scene);

    // Wait for the worker to publish its event. Deleting the first scene stops
    // the outer loop, but the remaining queue must still drain in this pass.
    HANDLE thread = app.disposal_thread.Launch(Application::DisposalThread, 0);
    assert(thread);
    WaitForEventHandle(&app.disposal_event);
    assert(SetEvent(app.disposal_event));
    assert(WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0);
    app.disposal_thread.Join();
    app.disposal_event = 0;
    assert(destroyed == 2 && app.retired.empty());
}

// The gamepad count vector and the pause menu share these public methods.
// Inserting a value already in the vector tests the source index across growth.
static void CheckButtonCounts() {
    std::vector<unsigned> counts;
    counts.push_back(6);
    counts.push_back(12);
    counts.push_back(counts.front());
    assert(counts.size() == 3 && counts[2] == 6);
    std::vector<unsigned>::iterator entry = counts.insert(counts.begin() + 1, counts.back());
    assert(entry == counts.begin() + 1 && *entry == 6);
    assert(counts.size() == 4 && counts[0] == 6 && counts[2] == 12 && counts[3] == 6);
}

int main() {
    CheckButtonCounts();
    assert(!g_GraphicsDevice.direct3d && !g_GraphicsDevice.device);
    assert(!g_GraphicsDevice.swap_chain && g_GraphicsDevice.listeners.empty());
    assert(g_GraphicsDevice.unknown_1a8 == 0);
    assert(!g_Palette.depth && !g_Palette.colors);
    // Give the exit routine storage to release, independent of any asset file.
    g_Palette.depth = 16;
    g_Palette.colors = static_cast<unsigned char*>(::operator new(256 * sizeof(unsigned short)));
    Application& app = g_Application;
    // These three globals are constructed by the startup object before main.
    assert(app.running && !app.current && !app.pending && app.retired.empty());
    assert(!g_TextureManager.handles.generation);
    for (int i = 0; i < CTextureManager::kStageCount; ++i) {
        assert(!g_TextureManager.bound[i]);
    }
    const ApplicationSettings& settings = app.settings;
    assert(!settings.window && !settings.instance && !settings.width && !settings.height);
    assert(settings.graphics && settings.input && settings.sound && settings.show_cursor);
    assert(!settings.ime && !settings.show_fps && !settings.threaded_drawing);
    assert(!settings.use_converted_assets && !settings.manager && !settings.fade);
    assert(!settings.sound_flags && !settings.first_scene);

    app.running = true;
    PostQuitMessage(0);
    app.PumpMessages();
    assert(!resets && app.running);
    g_GraphicsDevice.status = D3DERR_DEVICENOTRESET;
    app.PumpMessages();
    assert(resets == 1 && !app.running);

    assert(!Application::UpdateThread(0) && update_calls == 1);
    CheckRendering();
    CheckDisposal();
    CheckWindowMessages();
    CheckFrameTimer();

    ApplicationSettings options;
    options.window = GetDesktopWindow();
    options.instance = GetModuleHandleA(0);
    options.width = 640;
    options.height = 480;
    options.sound = false;
    options.ime = true;
    options.threaded_drawing = true;
    options.use_converted_assets = true;
    options.manager = new Manager;
    options.fade = new Fade;
    options.first_scene = 7;
    assert(app.Initialize(options));
    assert(g_System.instance == options.instance);
    const size_t length = strlen(g_System.app_directory);
    assert(length && g_System.app_directory[length - 1] == '\\');
    assert(creation_attempts == 3 && renderer_ready);
    assert(app.manager == options.manager && app.fade == options.fade);
    assert(app.current_id == -1 && app.requested_id == 7 && !app.current && app.pending);

    assert(WaitForSingleObject(app.updates_thread.handle, 5000) == WAIT_OBJECT_0);
    assert(update_calls == 2);
    WaitForEventHandle(&app.disposal_event);
    WaitForEventHandle(&app.render_event);
    app.scene_lock.Enter();
    app.current = app.pending;
    app.pending = 0;
    app.scene_lock.Leave();
    assert(!Application::LoadSceneThread(0));
    assert(app.pending && app.pending != app.current);
    assert(g_DirectInput.input == &adapter);
    app.Shutdown();
    assert(!g_DirectInput.input);
    timeEndPeriod(1);
    assert(!app.manager && !app.fade && shutdown_step == 7);
    return 0;
}
