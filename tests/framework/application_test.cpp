#define CINTERFACE
#define WINSOCK_API_LINKAGE
#include <winsock2.h>

#include "framework/application.h"
#include "graphics/device.h"
#include "graphics/fade.h"
#include "input/direct_input.h"
#include "input/ime.h"
#include "input/keyboard.h"
#include "io/csv.h"
#include "io/text_resource.h"
#include "io/system.h"
#include "sound/direct_sound.h"
#include "texture/palette.h"
#include "message_checks.h"
#include "timer_checks.h"
#include "session_checks.h"
#include "../network/session_fixture.h"

#include <assert.h>
#include <stdexcept>

CSystem g_System;
CRenderer g_Renderer;

static int resets;
static int shutdown_step;

#include "resource_checks.h"
#include "audio_checks.h"
#include "startup_checks.h"
#include "render_checks.h"
#include "update_checks.h"

static int update_calls;
static int destroyed;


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
    virtual void Update() {
        assert(g_DirectInput.pad_states[0].lX == 11 && g_DirectInput.pad_states[1].lX == 12);
        ++update_calls;
        throw 1;
    }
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

static ULONG STDMETHODCALLTYPE ReleaseInput(IDirectInput8A* input) {
    assert(g_DirectInput.input == input && ++shutdown_step == 5);
    assert(released_pads == 2 && g_DirectInput.pads.empty());
    return 0;
}

// Only the external reader is replaced. Exercise the CSV and keyboard
// code in the same native object as gamepad enumeration.
bool __fastcall TextResource::Open(const char* path) {
    assert(!strcmp(path, "keys.csv"));
    const char keys[] = "key,action\n1,confirm_with_long_button_label\n";
    size = sizeof(keys) - 1;
    text = new char[size + 1];
    memcpy(text, keys, size + 1);
    return true;
}

static void CheckInputTables() {
    Csv csv;
    assert(csv.Load("keys.csv") && csv.rows.size() == 2);
    // Walk the fields using the public string iterator. Row dereference has
    // a private calling convention inside VC8's table parser.
    assert(*csv.field == "key" && *++csv.field == "action");
    assert(csv.NextRow() && *csv.field == "1");
    assert(*++csv.field == "confirm_with_long_button_label" && !csv.NextRow());

    Keyboard keys;
    keys.Reset();
    for (int i = 0; i < 256; ++i) {
        keys.Watch(static_cast<unsigned char>(i));
        keys.Watch(static_cast<unsigned char>(i));
    }
    assert(keys.watched.size() == 256);
    for (int i = 0; i < 256; ++i)
        assert(keys.watched[i] == i);

    // Clear both a populated and an empty range. Reusing the vector should
    // keep its allocation and expose only the newly watched key.
    const size_t capacity = keys.watched.capacity();
    keys.Reset();
    assert(keys.watched.empty() && keys.watched.capacity() == capacity);
    keys.Reset();
    keys.Watch(DIK_SPACE);
    assert(keys.watched.size() == 1 && keys.watched[0] == DIK_SPACE);
    assert(keys.watched.capacity() == capacity);
}

static void CheckDisposal() {
    Application& app = g_Application;
    // Only the frame loop calls the private LTCG list insertion routine.
    // Queue two owned scenes with an empty slot between them.
    update_checks::TestManager manager;
    RenderProbe placeholder;
    app.manager = &manager;
    app.current = new Scene;
    app.current_id = 0;
    app.disposal_event = CreateEventA(0, FALSE, FALSE, 0);
    assert(app.disposal_event);
    for (int id = 1; id <= 3; ++id) {
        app.requested_id = id;
        app.pending = id == 2 ? static_cast<IScene*>(new Scene) : &placeholder;
        update_checks::Frame("M");
        assert(app.current_id == id && app.retired.size() == id);
        if (id == 2) {
            assert(app.retired.back() == &placeholder);
            app.retired.back() = 0;
        }
    }
    assert(CloseHandle(app.disposal_event));
    app.disposal_event = 0;
    app.current = 0;
    app.manager = 0;
    app.running = true;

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

    // In-place insertion covers both a short and a long trailing range.
    counts.reserve(15);
    const unsigned* storage = &counts.front();
    counts.insert(counts.begin(), 0u, counts.back());
    assert(counts.size() == 4);
    counts.insert(counts.begin() + 1, 2u, counts[2]);
    counts.insert(counts.end() - 1, 3u, counts[1]);
    const unsigned expected[] = { 6, 12, 12, 6, 12, 12, 12, 12, 6 };
    assert(counts.size() == 9 && &counts.front() == storage);
    for (size_t i = 0; i < counts.size(); ++i) {
        assert(counts[i] == expected[i]);
    }

    // Grow while the repeated value refers to an element in the old storage.
    counts.insert(counts.begin() + 3, 15u, counts.front());
    assert(counts.size() == 24 && counts.capacity() >= 24);
    for (size_t i = 0; i < counts.size(); ++i) {
        assert(counts[i] == (i < 3 ? expected[i] : i < 18 ? 6 : expected[i - 15]));
    }

    // Overflow is rejected before allocation and leaves the sequence intact.
    // The catch funclet cannot call the private LTCG subscript operator.
    storage = &counts.front();
    try {
        counts.insert(counts.end(), counts.max_size(), counts.back());
        assert(false);
    } catch (const std::length_error&) {
        assert(counts.size() == 24 && storage == &counts.front());
        assert(storage[19] == 12 && counts.back() == 6);
    }
}

int main() {
    CheckAudioState();
    CheckSessionLifetime();
    // Exercise the framework and startup providers selected by the full build.
    CheckQueueGrowth();
    CheckPeerIndex();
    CheckReceipt();
    CheckButtonCounts();
    CheckInputTables();
    assert(!g_GraphicsDevice.direct3d && !g_GraphicsDevice.device);
    assert(!g_GraphicsDevice.swap_chain && g_GraphicsDevice.listeners.empty());
    assert(g_GraphicsDevice.unknown_1a8 == 0);
    assert(!g_Palette.depth && !g_Palette.colors);
    // Give the exit routine storage to release, independent of any asset file.
    g_Palette.depth = 16;
    g_Palette.colors = static_cast<unsigned char*>(::operator new(256 * sizeof(unsigned short)));
    Application& app = g_Application;
    // The startup object constructs the application and texture manager before main.
    assert(app.running && !app.current && !app.pending && app.retired.empty());
    assert(!g_TextureManager.handles.generation);
    for (int i = 0; i < CTextureManager::kStageCount; ++i) {
        assert(!g_TextureManager.bound[i]);
    }
    CheckResources();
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
    // The recording device reports a lost frame and wakes the message pump.
    g_GraphicsDevice.direct3d = Direct3DCreate9(D3D_SDK_VERSION);
    g_GraphicsDevice.device = &device;
    app.PumpMessages();
    assert(resets == 1 && !app.running);

    assert(!Application::UpdateThread(0) && !app.running && g_FrameTimer.events.empty());
    CheckRendering();
    CheckWindowMessages();
    CheckFrameTimer();
    update_checks::CheckUpdateLoop();
    CheckDisposal();
    GraphicsDevice::Shutdown();
    assert(!g_GraphicsDevice.device && !g_GraphicsDevice.direct3d && !g_GraphicsDevice.swap_chain);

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
    assert(update_calls == 1 && !app.running && g_FrameTimer.events.size() == 2);
    WaitForEventHandle(&app.disposal_event);
    WaitForEventHandle(&app.render_event);
    app.scene_lock.Enter();
    app.current = app.pending;
    app.pending = 0;
    app.scene_lock.Leave();
    assert(!Application::LoadSceneThread(0));
    assert(app.pending && app.pending != app.current);
    assert(g_DirectInput.input == &adapter);
    assert(!g_Listener && !g_Primary && !g_SoundDevice);
    IDirectSound8Vtbl sound_methods = {};
    sound_methods.Release = ReleaseSound;
    IDirectSound8 sound = { &sound_methods };
    g_SoundDevice = &sound;
    app.Shutdown();
    assert(!g_SoundDevice && g_GraphicsDevice.listeners.empty());
    assert(!g_GraphicsDevice.device && !g_GraphicsDevice.direct3d && !g_GraphicsDevice.swap_chain);
    assert(!g_DirectInput.input);
    timeEndPeriod(1);
    assert(!app.manager && !app.fade && shutdown_step == 7);
    assert(!decoder_fixture::opened && !decoder_fixture::reads);
    return 0;
}
