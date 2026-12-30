#include "framework/application.h"
#include "framework/frame_timer.h"
#include "graphics/device.h"
#include "graphics/fade.h"
#include "input/direct_input.h"

#include <float.h>
#include <mmsystem.h>
#include <string.h>

void Application::ActivateScene() {
    if (!pending) {
        return;
    }
    EnterCriticalSection(&scene_lock.section);
    IScene* previous = current;
    current = pending;
    pending = 0;
    LeaveCriticalSection(&scene_lock.section);
    if (previous) {
        previous->Leave(requested_id);
        retired.push_back(previous);
        SetEvent(disposal_event);
    }
    if (current) {
        current->Enter(current_id);
    }
    current_id = requested_id;
}

static __forceinline void MeasureFrameRate(Application& app) {
    if (timeGetTime() - app.previous_time >= 1000) {
        app.update_fps = app.updates;
        app.draw_fps = app.draws;
        app.delayed_fps = app.delayed_draws;
        app.previous_time += 1000;
        app.updates = 0;
        app.draws = 0;
        app.delayed_draws = 0;
        if (app.settings.show_fps) {
            char caption[256];
            wsprintfA(caption, "%s    Game:%dFPS    Draw:%d+%dFPS", "",
                      app.update_fps, app.draw_fps, app.delayed_fps);
            SetWindowTextA(app.window, caption);
        }
    }
}

static __forceinline void PollInput() {
    PollGamepads();
    DirectInput& input = g_DirectInput;
    if (input.keyboard &&
        FAILED(input.keyboard->GetDeviceState(sizeof(KeyboardState), &input.keyboard_state))) {
        input.keyboard->Acquire();
        memset(&input.keyboard_state, 0, sizeof(KeyboardState));
    }
    if (input.mouse && FAILED(input.mouse->GetDeviceState(sizeof(g_MouseState), &g_MouseState))) {
        input.mouse->Acquire();
    }
}

__forceinline void Application::UpdateScene() {
    manager->Update();
    if (current_id == requested_id) {
        if (fade) {
            fade->Update();
        }
        if (current) {
            requested_id = current->Update();
            if (requested_id == -1) {
                running = false;
                return;
            }
            ++updates;
        }
        if (requested_id != current_id) {
            load_thread.Launch(Application::LoadSceneThread, 0);
        }
    } else if (!fade || fade->FadeOut()) {
        ActivateScene();
    }
}

static __forceinline void DrawFrame(Application& app) {
    if (!g_Renderer.present_pending) {
        EnterCriticalSection(&g_GraphicsDevice.lock.section);
        g_Renderer.present_pending = false;
        LeaveCriticalSection(&g_GraphicsDevice.lock.section);

        // Each layer gets a draw call, even when an earlier layer skipped the frame.
        bool draw = true;
        if (app.current) {
            draw &= app.current->Draw();
        } else {
            draw = false;
        }
        draw &= app.manager->Draw();
        if (app.fade) {
            draw &= app.fade->Draw();
        }
        if (draw) {
            EnterCriticalSection(&g_GraphicsDevice.lock.section);
            g_Renderer.present_pending = true;
            LeaveCriticalSection(&g_GraphicsDevice.lock.section);
            if (CRenderer::Present()) {
                ++app.draws;
            } else {
                SetEvent(app.render_event);
            }
        }
    } else {
        SetEvent(app.render_event);
    }
}

void Application::UpdateLoop() {
    Application& app = g_Application;
    HANDLE event = FrameTimer::Register();
    unsigned int control;
    _controlfp_s(&control, 0, 0);
    _controlfp_s(&control, _RC_UP, _MCW_RC);
    try {
        while (app.running) {
            MeasureFrameRate(app);
            if (app.settings.input) {
                PollInput();
            }
            app.UpdateScene();
            if (!app.settings.threaded_drawing) {
                DrawFrame(app);
            }
            FrameTimer::Wait(event);
        }
    } catch (int) {
        app.running = false;
    }
    _controlfp_s(&control, _CW_DEFAULT, ~0u);
    FrameTimer::Unregister(event);
}
