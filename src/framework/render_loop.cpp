#include "framework/application.h"
#include "graphics/fade.h"
#include "graphics/present.h"

void Application::RenderLoop() {
    Application& app = g_Application;
    app.render_event = CreateEventA(0, FALSE, FALSE, 0);
    try {
        if (app.settings.threaded_drawing) {
            bool pause = false;
            while (app.running) {
                if (TryEnterCriticalSection(&app.scene_lock.section) > 0) {
                    bool draw = false;
                    if (app.current) {
                        draw = app.current->Draw();
                    }
                    if (draw && app.fade) {
                        draw = app.fade->Draw();
                    }
                    if (draw) {
                        CRenderer::Present();
                        ++app.draws;
                    } else {
                        pause = true;
                    }
                    LeaveCriticalSection(&app.scene_lock.section);
                    if (!pause) {
                        continue;
                    }
                }
                WaitForSingleObject(app.render_event, 1);
                pause = false;
            }
        } else {
            // When the update loop draws, only retry deferred presentations here.
            HANDLE timer = CreateEventA(0, FALSE, FALSE, 0);
            WaitForSingleObject(app.render_event, INFINITE);
            while (app.running) {
                for (int i = 0; i < 16; ++i) {
                    if (PresentPendingFrame()) {
                        ++app.delayed_draws;
                        break;
                    }
                    WaitForSingleObject(timer, 1);
                }
                WaitForSingleObject(app.render_event, INFINITE);
            }
            CloseHandle(timer);
        }
    } catch (int) {
        app.running = false;
    }
    CloseHandle(app.render_event);
}
