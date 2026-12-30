#pragma once

#include "../effects/weather_support.h"
#include "../effects/effect_program_checks.h"
#include "input/progress.h"

#include "../graphics/effect_api.h"

static ID3DXEffect g_Effect;
static int g_EffectStep;
static unsigned int g_EffectReleases;
static GameProgress g_Progress;
static WeatherManager g_Weather;
static int g_LastWeather;
static std::vector<int> g_Passes;
static LPTHREAD_START_ROUTINE g_LoadEntry;
static LPTHREAD_START_ROUTINE g_ReleaseEntry;
static bool g_StopWorker;

WeatherManager* g_WeatherManager;
BackgroundManager* g_BackgroundManager;
unsigned char g_StageId;

GameProgress* GetGameProgress() {
    return &g_Progress;
}

void GameProgress::UnlockStage(int stage) {
    stages.insert(stage);
}

void UpdateStageWeather(int weather) {
    g_LastWeather = weather;
}

void WeatherManager::Update() {}

void WeatherManager::DrawSky() {
    g_Passes.push_back(0);
}

void WeatherManager::DrawEffects(char layer) {
    g_Passes.push_back(layer);
}

// Capture both entry points. The tests dispatch each queue synchronously
// after observing its event, then stop its loop at the texture boundary.
WorkerThread::WorkerThread() : handle(0), id(0) {}

WorkerThread::~WorkerThread() {}

bool WorkerThread::Start(LPTHREAD_START_ROUTINE entry, void* data) {
    g_BackgroundManager = static_cast<BackgroundManager*>(data);
    if (this == &g_BackgroundManager->loader) {
        g_LoadEntry = entry;
    } else {
        assert(this == &g_BackgroundManager->disposer);
        g_ReleaseEntry = entry;
    }
    return true;
}

void WorkerThread::Join() {
    assert(!g_BackgroundManager->running);
}

void WorkerThread::SetPriority(int priority) {
    assert(this == &g_BackgroundManager->disposer && priority == THREAD_PRIORITY_IDLE);
}

static void StopAtTexture() {
    if (g_StopWorker) {
        g_BackgroundManager->running = false;
        g_StopWorker = false;
    }
}

CBaseEffect::CBaseEffect() : effect(0) {}

CBaseEffect::~CBaseEffect() {
    assert(!effect);
}

void CBaseEffect::OnDeviceLost() {}
void CBaseEffect::OnDeviceReset() {}

bool CBaseEffect::Create(const void* source, unsigned int size) {
    assert(source == g_BackgroundEffect && size == sizeof(g_BackgroundEffect));
    CheckEffectProgram(source, size, 5, 1);
    effect = &g_Effect;
    return true;
}

void CBaseEffect::Release() {
    assert(effect == &g_Effect);
    effect = 0;
    ++g_EffectReleases;
    g_BackgroundManager = 0;
}

static HRESULT WINAPI SetVector(ID3DXEffect*, D3DXHANDLE name, const D3DXVECTOR4* vector) {
    assert(g_EffectStep < 2);
    assert(!strcmp(name, g_EffectStep ? "v4Arg1" : "v4Arg0"));
    float values[4];
    memcpy(values, vector, sizeof(values));
    assert(values[0] == 0.5f && values[1] == 0.5f && values[2] == 1 && values[3] == 1);
    ++g_EffectStep;
    return D3D_OK;
}

static HRESULT WINAPI CommitChanges(ID3DXEffect*) {
    assert(g_EffectStep == 2);
    ++g_EffectStep;
    return D3D_OK;
}

static HRESULT WINAPI BeginEffect(ID3DXEffect*, UINT* passes, DWORD flags) {
    assert(g_EffectStep == 3 && !passes && !flags);
    ++g_EffectStep;
    return D3D_OK;
}

static HRESULT WINAPI BeginPass(ID3DXEffect*, UINT pass) {
    assert(g_EffectStep == 4 && !pass);
    ++g_EffectStep;
    return D3D_OK;
}

static HRESULT WINAPI EndPass(ID3DXEffect*) {
    assert(g_EffectStep == 6);
    ++g_EffectStep;
    return D3D_OK;
}

static HRESULT WINAPI EndEffect(ID3DXEffect*) {
    assert(g_EffectStep == 7);
    ++g_EffectStep;
    return D3D_OK;
}

static void SetUpEffect() {
    static ID3DXEffectVtbl methods;
    methods.SetVector = SetVector;
    methods.CommitChanges = CommitChanges;
    methods.Begin = BeginEffect;
    methods.BeginPass = BeginPass;
    methods.EndPass = EndPass;
    methods.End = EndEffect;
    g_Effect.lpVtbl = &methods;
}
