#include "background/manager.h"
#include "background/background.h"
#include "input/progress.h"

// The effect program is supplied by the game.
extern const unsigned char g_BackgroundEffect[0x4d0];

BackgroundManager::BackgroundManager() {
    overlay.Create(g_BackgroundEffect, sizeof(g_BackgroundEffect));
    running = true;
    load_ready = CreateEventA(0, FALSE, FALSE, 0);
    release_ready = CreateEventA(0, FALSE, FALSE, 0);
    loader.Start(LoaderMain, this);
    disposer.Start(ReleaserMain, this);
    disposer.SetPriority(THREAD_PRIORITY_IDLE);
}

BackgroundManager::~BackgroundManager() {
    running = false;
    SetEvent(load_ready);
    SetEvent(release_ready);
    loader.Join();
    disposer.Join();
    CloseHandle(load_ready);
    CloseHandle(release_ready);
    while (retiring.size() != 0) {
        delete retiring.front();
        retiring.pop_front();
    }
    while (!layers.empty()) {
        delete layers.front();
        layers.pop_front();
    }
    overlay.Release();
}

void BackgroundManager::Reset() {
    frame = 0;
    vertices[0].x = -0.5f;
    vertices[0].y = -0.5f;
    vertices[1].x = 639.5f;
    vertices[1].y = -0.5f;
    vertices[2].x = -0.5f;
    vertices[2].y = 479.5f;
    vertices[3].x = 639.5f;
    vertices[3].y = 479.5f;
    vertices[0].z = vertices[1].z = vertices[2].z = vertices[3].z = 1;
    vertices[0].rhw = vertices[1].rhw = vertices[2].rhw = vertices[3].rhw = 1;
    vertices[0].color = vertices[1].color = vertices[2].color = vertices[3].color = 0xffffffff;
    u[0] = v[0] = 0;
    u[1] = v[1] = 0.3f;
    visibility = 255;
    visibility_delta = 0;
    tint.x = tint.y = tint.z = 0;
    offset.x = offset.y = 0;
    // Reset defers destruction to the release thread.
    while (!layers.empty()) {
        retiring.push_back(layers.front());
        layers.pop_front();
    }
    SetEvent(release_ready);
}

void BackgroundManager::ChangeStage(int stage, int fade_frames, bool asynchronous) {
    g_StageId = static_cast<unsigned char>(stage);
    float step = fade_frames ? 1.0f / fade_frames : 0;
    GetGameProgress()->UnlockStage(stage);
    if (asynchronous && !layers.empty() && fade_frames > 0) {
        StageRequest request = {stage, step};
        requests.push_back(request);
        SetEvent(load_ready);
    } else {
        LoadStage(stage, step);
    }
}

void BackgroundManager::LoadLoop() {
    while (running) {
        WaitForSingleObject(load_ready, INFINITE);
        while (!requests.empty()) {
            LoadStage(requests.front().stage, requests.front().opacity_step);
            requests.pop_front();
        }
    }
}

void BackgroundManager::ReleaseLoop() {
    while (running) {
        WaitForSingleObject(release_ready, INFINITE);
        while (!retiring.empty()) {
            delete retiring.front();
            retiring.pop_front();
        }
    }
}

DWORD WINAPI BackgroundManager::LoaderMain(void* data) {
    if (SUCCEEDED(CoInitialize(0))) {
        static_cast<BackgroundManager*>(data)->LoadLoop();
        CoUninitialize();
    }
    return 0;
}

DWORD WINAPI BackgroundManager::ReleaserMain(void* data) {
    if (SUCCEEDED(CoInitialize(0))) {
        static_cast<BackgroundManager*>(data)->ReleaseLoop();
        CoUninitialize();
    }
    return 0;
}
