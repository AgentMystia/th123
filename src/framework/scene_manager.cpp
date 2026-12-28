#include "framework/scene_manager.h"

#include "game/overlay.h"
#include "game/scene.h"
#include "game/startup.h"
#include "graphics/renderer.h"
#include "input/controls.h"
#include "sound/manager.h"
#include "sound/stream.h"

void CSceneManager::Initialize() {
    g_Renderer.SetFilterMode(kFilterPoint);
    g_Renderer.SetCullMode(D3DCULL_NONE);
    g_Renderer.SetDepth(false, false);
    g_Renderer.SetAlpha(true, true);
    g_Renderer.SetBlendMode(kBlendAlpha);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
    g_Renderer.SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
    g_Renderer.SetSamplerState(1, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
    g_Renderer.SetSamplerState(1, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);

    g_Streams.Initialize();
    g_SoundManager.Initialize();
    InitializeGame();
    RequestScene(kLoadCommon);
}

void CSceneManager::Shutdown() {
    ShutdownGame();
    g_SoundManager.Shutdown();
    g_Streams.Shutdown();
}

void CSceneManager::Update() {
    UpdateInput();
}

bool CSceneManager::Draw() {
    return DrawOverlays();
}
