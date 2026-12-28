#define CINTERFACE
#include "framework/scenes.h"
#include "../graphics/device_log.h"
#include "game/scene.h"
#include "input/controls.h"

static int task;
static int menu_reads;
static unsigned int loads;
static unsigned int releases;

bool RequestScene(int next) {
    assert(next == kLoadBattle && !task);
    task = next;
    return true;
}

int PendingScene() { return task; }

const InputCounters* MenuCounters() {
    ++menu_reads;
    return 0;
}

template<>
IDirect3DTexture9** CHandleManager<IDirect3DTexture9*>::Lookup(ResourceHandle handle) {
    static IDirect3DTexture9* texture = &g_TestTexture;
    assert(handle.value > releases && handle.value <= loads);
    return &texture;
}

TextureHandle CTextureManager::Load(const char* path, unsigned int* width, unsigned int* height) {
    const char* files[] = {
        "data/scene/logo/0000.bmp",
        "data/scene/logo/kitou.bmp",
        "data/scene/logo/gear.bmp"
    };
    assert(loads < 3 && !strcmp(path, files[loads]));
    TextureHandle handle(++loads);
    if (width || height) {
        assert(width && height);
        GetSize(handle, width, height);
    }
    return handle;
}

void CTextureManager::GetSize(TextureHandle texture, unsigned int* width, unsigned int* height) {
    *width = texture == 3 ? 64 : 640;
    *height = texture == 3 ? 64 : 480;
}

bool CTextureManager::Release(TextureHandle texture) {
    assert(texture.value == ++releases);
    return true;
}

static void CheckLogo() {
    CLogo logo;
    for (int i = 0; i < 179; ++i) {
        assert(logo.Update() == kSceneLogo);
    }
    task = kLoadCommon;
    assert(logo.Update() == kSceneLogo && menu_reads == 179);
    task = 0;
    assert(logo.Update() == kSceneTitle && menu_reads == 180);
    assert(logo.Draw() && g_Log.draw_count == 1);
    const DrawCall& logo_draw = g_Log.draws[0];
    assert(logo_draw.texture == 1 && logo_draw.vertices[0].x == -0.5f);
    assert(logo_draw.vertices[3].x == 639.5f && logo_draw.vertices[3].y == 479.5f);
}

static void CheckLoading() {
    CLoading loading;
    assert(task == kLoadBattle && loading.gear.transform.origin.x == 31.5f);
    assert(loading.Update() == kSceneLoading);
    assert(loading.Draw() && g_Log.draw_count == 4);
    assert(g_Log.draws[1].texture == 2 && g_Log.draws[2].texture == 3);
    assert(g_Log.draws[3].texture == 3 && loading.gear.transform.rotation == -1.0f);
    assert(g_Log.sampler_writes == 6 && g_Renderer.state.filter == kFilterPoint);

    task = 0;
    assert(loading.Update() == kSceneBattle);
    g_Log.begin_result = D3DERR_DEVICELOST;
    assert(!loading.Draw() && g_Log.draw_count == 4 && g_Log.ends == 2);
}

int main() {
    AttachDevice();
    CheckLogo();
    assert(releases == 1);
    CheckLoading();
    assert(loads == 3 && releases == 3);
    return 0;
}
