#pragma once

#include <float.h>

// Run the real update loop one frame at a time after CheckFrameTimer has
// stopped the tick thread. Supply the tick from the manager's Update call.
namespace update_checks {

static char calls[32];
static int used;
static void Record(char call) {
    assert(used + 1 < sizeof(calls));
    calls[used++] = call;
    calls[used] = 0;
}

struct TestScene : IScene {
    TestScene() : next(4), draw(false) {}
    virtual int Update() { Record('U'); return next; }
    virtual bool Draw() { Record('D'); return draw; }
    virtual void Leave(int id) { assert(id == 5); Record('L'); }
    virtual void Enter(int id) { assert(id == 4); Record('E'); }
    int next;
    bool draw;
};

struct TestManager : ISceneManager {
    TestManager() : stop(true) {}
    virtual void Initialize() {}
    virtual void Shutdown() {}
    virtual void Update() {
        unsigned control;
        assert(!_controlfp_s(&control, 0, 0) && (control & _MCW_RC) == _RC_UP);
        Record('M');
        assert(SetEvent(g_FrameTimer.events.back()));
        if (stop) {
            g_Application.running = false;
        }
    }
    virtual bool Draw() { Record('O'); return true; }
    virtual IScene* Create(int id) { assert(id == 5); return &loaded; }
    bool stop;
    TestScene loaded;
};

struct TestFade : IFade {
    TestFade() : complete(false) {}
    virtual bool Initialize() { return true; }
    virtual void Shutdown() {}
    virtual bool Update() { Record('F'); return false; }
    virtual bool FadeOut() { Record('W'); return complete; }
    virtual bool Draw() { Record('A'); return true; }
    bool complete;
};

static HRESULT WINAPI ReadDevice(IDirectInputDevice8A* device, DWORD size, void* data) {
    if (device == g_DirectInput.keyboard) {
        assert(size == sizeof(KeyboardState) && data == &g_DirectInput.keyboard_state);
        Record('k');
    } else {
        assert(device == g_DirectInput.mouse);
        assert(size == sizeof(DIMOUSESTATE2) && data == &g_MouseState);
        Record('m');
    }
    return DIERR_INPUTLOST;
}

static HRESULT WINAPI Reacquire(IDirectInputDevice8A* device) {
    Record(device == g_DirectInput.keyboard ? 'K' : 'P');
    return DIERR_OTHERAPPHASPRIO;
}

static void Frame(const char* expected) {
    const size_t before = g_FrameTimer.events.size();
    used = 0;
    calls[0] = 0;
    g_Application.running = true;
    Application::UpdateLoop();
    assert(!g_Application.running && g_FrameTimer.events.size() == before);
    assert(!strcmp(calls, expected));
    unsigned control;
    assert(!_controlfp_s(&control, 0, 0) && (control & _MCW_RC) == _RC_NEAR);
}

static void CheckUpdateLoop() {
    Application& app = g_Application;
    assert(!g_FrameTimer.running);
    TestManager manager;
    TestFade fade;
    TestScene scene;
    app.manager = &manager;
    app.fade = &fade;
    app.current = &scene;
    app.requested_id = app.current_id = 4;
    app.render_event = CreateEventA(0, FALSE, FALSE, 0);
    app.disposal_event = CreateEventA(0, FALSE, FALSE, 0);
    assert(app.render_event && app.disposal_event);
    app.settings.threaded_drawing = false;
    app.settings.input = true;
    IDirectInputDevice8AVtbl methods = {};
    methods.GetDeviceState = ReadDevice;
    methods.Acquire = Reacquire;
    IDirectInputDevice8A keyboard = {&methods};
    IDirectInputDevice8A mouse = {&methods};
    g_DirectInput.keyboard = &keyboard;
    g_DirectInput.mouse = &mouse;
    memset(&g_DirectInput.keyboard_state, 0x80, sizeof(KeyboardState));
    g_MouseState.lX = 25;

    // Only the keyboard is cleared on read failure. All layers still draw
    // when the current scene declines a frame, but nothing is presented.
    const DWORD start = timeGetTime() - 1050;
    app.previous_time = start;
    app.updates = 61;
    app.draws = 53;
    app.delayed_draws = 3;
    presentation_attempts = 0;
    Frame("kKmPMFUDOA");
    assert(app.previous_time == start + 1000);
    assert(app.update_fps == 61 && app.draw_fps == 53 && app.delayed_fps == 3);
    assert(app.updates == 1 && !app.draws && !app.delayed_draws);
    assert(!presentation_attempts && !g_Renderer.present_pending);
    KeyboardState empty = {};
    assert(!memcmp(&empty, &g_DirectInput.keyboard_state, sizeof(empty)));
    assert(g_MouseState.lX == 25);
    g_DirectInput.keyboard = g_DirectInput.mouse = 0;
    app.settings.input = false;

    // An outstanding frame wakes the render thread without another draw.
    scene.draw = true;
    g_Renderer.present_pending = true;
    Frame("MFU");
    assert(!presentation_attempts && g_Renderer.present_pending);
    assert(WaitForSingleObject(app.render_event, 0) == WAIT_OBJECT_0);
    g_Renderer.present_pending = false;
    busy_attempts = 1;
    Frame("MFUDOA");
    assert(presentation_attempts == 1 && g_Renderer.present_pending && !app.draws);
    assert(WaitForSingleObject(app.render_event, 0) == WAIT_OBJECT_0);
    g_Renderer.present_pending = false;
    Frame("MFUDOA");
    assert(presentation_attempts == 2 && !g_Renderer.present_pending && app.draws == 1);

    // Use the load worker, keep the old scene until fade-out completes,
    // then hand it to the disposal queue and enter the replacement.
    app.settings.threaded_drawing = true;
    scene.next = 5;
    Frame("MFU");
    assert(WaitForSingleObject(app.load_thread.handle, 5000) == WAIT_OBJECT_0);
    app.load_thread.Join();
    assert(app.requested_id == 5 && app.current_id == 4 && app.pending == &manager.loaded);
    Frame("MW");
    assert(app.current == &scene && app.retired.empty());
    fade.complete = true;
    Frame("MWLE");
    assert(app.current == &manager.loaded && !app.pending && app.current_id == 5);
    assert(WaitForSingleObject(app.disposal_event, 0) == WAIT_OBJECT_0);
    assert(app.retired.size() == 1 && app.retired.front() == &scene);
    app.retired.pop_front();

    // A request can precede the worker publishing a pending scene.
    app.requested_id = 6;
    app.fade = 0;
    Frame("M");
    assert(app.current_id == 5 && app.current == &manager.loaded && !app.pending);
    assert(WaitForSingleObject(app.disposal_event, 0) == WAIT_TIMEOUT);

    // Let the scene's -1 result end the loop itself.
    app.requested_id = app.current_id;
    manager.stop = false;
    manager.loaded.next = -1;
    const int updates = app.updates;
    Frame("MU");
    assert(app.requested_id == -1 && app.updates == updates && !app.load_thread.handle);
    app.current = 0;
    app.manager = 0;
    assert(CloseHandle(app.render_event) && CloseHandle(app.disposal_event));
    app.render_event = app.disposal_event = 0;
}

} // namespace update_checks
