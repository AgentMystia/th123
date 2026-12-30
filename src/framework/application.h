#pragma once

#include "core/critical_section.h"
#include "core/worker_thread.h"

#include <list>

struct IFade;

struct IScene {
    virtual ~IScene() {}
    virtual int Update() = 0;
    virtual bool Draw() = 0;
    virtual void Unknown0c() {}
    virtual void Enter(int previous_id) {}
    virtual void Leave(int next_id) {}
};

struct ISceneManager {
    virtual void Initialize() = 0;
    virtual void Shutdown() = 0;
    virtual void Update() = 0;
    virtual bool Draw() = 0;
    virtual IScene* Create(int id) = 0;
};

struct ApplicationSettings {
    ApplicationSettings();

    HWND window;
    HINSTANCE instance;
    int width;
    int height;
    DWORD sound_flags;
    ISceneManager* manager;
    int first_scene;
    IFade* fade;
    bool graphics;
    bool input;
    bool sound;
    bool ime;
    bool show_cursor;
    bool threaded_drawing;
    bool show_fps;
    bool use_converted_assets;
};

TH123_SIZE(ApplicationSettings, 0x28);

class Application {
public:
    Application();
    bool Initialize(const ApplicationSettings& settings);
    void Shutdown();
    void PumpMessages();
    bool SetWindowed(bool windowed);
    LRESULT __stdcall HandleMessage(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

    static void UpdateLoop();
    static void RenderLoop();
    static DWORD WINAPI UpdateThread(void*);
    static DWORD WINAPI RenderThread(void*);
    static DWORD WINAPI LoadSceneThread(void*);
    static DWORD WINAPI DisposalThread(void*);

    HWND window;
    HINSTANCE instance;
    ApplicationSettings settings;
    int update_fps;
    int updates;
    DWORD previous_time;
    int draw_fps;
    int delayed_fps;
    int draws;
    int delayed_draws;
    bool running;
    WorkerThread updates_thread;
    WorkerThread render_thread;
    HANDLE render_event;
    WorkerThread load_thread;
    WorkerThread disposal_thread;
    ISceneManager* manager;
    IFade* fade;
    IScene* current;
    IScene* pending;
    // Ownership passes from the update thread to the disposal thread.
    std::list<IScene*> retired;
    HANDLE disposal_event;
    CCriticalSection scene_lock;
    int requested_id;
    int current_id;

private:
    void UpdateScene();
    void ActivateScene();
};

TH123_SIZE(Application, 0xb8);
TH123_OFFSET(Application, settings, 0x08);
TH123_OFFSET(Application, running, 0x4c);
TH123_OFFSET(Application, render_event, 0x60);
TH123_OFFSET(Application, manager, 0x74);
TH123_OFFSET(Application, current, 0x7c);
TH123_OFFSET(Application, retired, 0x84);
TH123_OFFSET(Application, scene_lock, 0x94);
TH123_OFFSET(Application, requested_id, 0xb0);

extern Application g_Application;
