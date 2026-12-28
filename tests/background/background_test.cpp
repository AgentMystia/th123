// Test stage logic through the real camera, sprite transformations and render state.
#define CINTERFACE
#include "background/background.h"
#include "background/manager.h"
#include "background/stages.h"
#include "core/sound.h"
#include "../graphics/test_device.h"
#include "graphics/renderer.h"

#include <assert.h>
#include <string>
#include <string.h>
#include <vector>

#include "manager_support.h"

CTextureManager g_TextureManager;
CRenderer g_Renderer;
Camera g_Camera;
int g_WeatherId;
float g_GroundHeight[kStageWidth];

static std::vector<std::string> g_Paths;
static std::vector<unsigned int> g_Drawn;
static std::vector<unsigned int> g_Released;
static bool g_LargeImage;
static int g_MissingTile = -1;
static DWORD g_AddressU;
static DWORD g_AddressV;
static bool g_CheckTiles;
static float g_FirstWidth;
static float g_LastWidth;

struct Fill {
    float top;
    float bottom;
    D3DCOLOR color;
};

static std::vector<Fill> g_Fills;

TextureHandle CTextureManager::Load(const char* path, unsigned int* width, unsigned int* height) {
    StopAtTexture();
    int index = int(g_Paths.size());
    g_Paths.push_back(path);
    if (index == g_MissingTile) {
        return 0;
    }
    TextureHandle id = index + 1;
    if (width && height) {
        GetSize(id, width, height);
    }
    return id;
}

void CTextureManager::GetSize(TextureHandle id, unsigned int* width, unsigned int* height) {
    *width = g_LargeImage && id == 1 ? 1280 : 256;
    *height = g_LargeImage && id == 1 ? 960 : 256;
}

bool CTextureManager::Release(TextureHandle id) {
    StopAtTexture();
    if (!id) {
        return false;
    }
    g_Released.push_back(id);
    return true;
}

void CTextureManager::Bind(TextureHandle id, unsigned int stage) {
    assert(stage < 2);
    bound[stage] = id;
}

void PlaySystemSound(unsigned int) {
    assert(false);
}

static HRESULT WINAPI Sampler(IDirect3DDevice9*, DWORD stage, D3DSAMPLERSTATETYPE state,
                              DWORD value) {
    assert(stage == 0);
    if (state == D3DSAMP_ADDRESSU) {
        g_AddressU = value;
    } else if (state == D3DSAMP_ADDRESSV) {
        g_AddressV = value;
    } else {
        assert(value == D3DTEXF_POINT || value == D3DTEXF_LINEAR);
    }
    return D3D_OK;
}

static HRESULT WINAPI RenderStateChange(IDirect3DDevice9*, D3DRENDERSTATETYPE, DWORD) {
    return D3D_OK;
}

void CEffectSprite::DrawColor(float red, float green, float blue) {
    if (g_CheckTiles) {
        assert(g_AddressU == D3DTADDRESS_CLAMP && g_AddressV == D3DTADDRESS_CLAMP);
        assert(red == 0.5f && green == 1 && blue == 0);
    }
    g_Drawn.push_back(texture);
}

static HRESULT WINAPI SetFormat(IDirect3DDevice9*, DWORD format) {
    assert(format == (D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1)
        || format == (D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX2)
        || format == (D3DFVF_XYZRHW | D3DFVF_DIFFUSE));
    return D3D_OK;
}

static HRESULT WINAPI Submit(IDirect3DDevice9*, D3DPRIMITIVETYPE type, UINT count,
                             const void* data, UINT stride) {
    assert(type == D3DPT_TRIANGLESTRIP && count == 2);
    if (stride == sizeof(OverlayVertex)) {
        assert(g_EffectStep == 5 && data == g_BackgroundManager->vertices);
        ++g_EffectStep;
        return D3D_OK;
    }
    if (stride == 20) {
        SpriteVertex first, last;
        memcpy(&first, data, stride);
        memcpy(&last, static_cast<const char*>(data) + 3 * stride, stride);
        assert(first.x == -0.5f && last.x == 639.5f && first.color == last.color);
        Fill fill = {first.y, last.y, first.color};
        g_Fills.push_back(fill);
        return D3D_OK;
    }
    assert(stride == sizeof(SpriteVertex));
    assert(g_Renderer.state.blend == kBlendAdd);
    const SpriteVertex* vertices = static_cast<const SpriteVertex*>(data);
    g_FirstWidth = g_LastWidth;
    g_LastWidth = vertices[1].x - vertices[0].x;
    g_Drawn.push_back(g_TextureManager.bound[0]);
    return D3D_OK;
}

static void SetUpCamera() {
    static IDirect3DDevice9Vtbl methods;
    static IDirect3DDevice9 device;
    methods.SetSamplerState = Sampler;
    methods.SetRenderState = RenderStateChange;
    methods.SetFVF = SetFormat;
    methods.DrawPrimitiveUP = Submit;
    device.lpVtbl = &methods;
    g_GraphicsDevice.device = g_Renderer.device = &device;

    // At unit scale these coordinates cancel the camera's translation.
    g_Camera.scale = 1;
    g_Camera.position.x = 960;
    g_Camera.position.y = 420;
}

static void TestDrawing(BGCommon& layer) {
    layer.offset.x = 700;
    layer.offset.y = 860;
    layer.tint.x = 0.5f;
    layer.tint.y = 1;
    layer.DrawBack();
    assert(g_Renderer.state.filter == kFilterPoint && g_Renderer.state.blend == kBlendAlpha);
    assert(g_AddressU == D3DTADDRESS_WRAP && g_AddressV == D3DTADDRESS_WRAP);
    assert(g_Drawn.size() == 5);
    assert(g_Drawn[0] == 1 && g_Drawn[1] == 2 && g_Drawn[2] == 3);
    assert(g_Drawn[3] == 7 && g_Drawn[4] == 9);

    // Keep tiles exactly touching either edge. The prior transform must not accumulate.
    g_Drawn.clear();
    layer.offset.x -= 256;
    layer.offset.y += 480;
    layer.DrawBack();
    assert(g_Drawn.size() == 4 && g_Drawn[0] == 1 && g_Drawn[3] == 4);
    assert(layer.tiles[0].transformed[3].x == 0 && layer.tiles[0].transformed[0].y == 480);
}

static void TestFading(BGCommon& layer) {
    layer.detail_textures.push_back(41);
    layer.details.push_back(layer.tiles[0]);
    layer.fade = BackgroundBase::kAppearing;
    layer.opacity_step = 0.25f;
    layer.UpdateFade();
    assert(layer.opacity == 0.25f && layer.fade == BackgroundBase::kAppearing);
    assert(layer.details[0].vertices[0].color == 0x3fffffff);
    assert(layer.tiles[29].vertices[3].color == 0x3fffffff);
    layer.opacity_step = 1;
    layer.UpdateFade();
    assert(layer.opacity == 1 && layer.fade == BackgroundBase::kVisible);
    assert(layer.tiles[0].vertices[0].color == 0xffffffff);
    layer.fade = BackgroundBase::kDisappearing;
    layer.opacity_step = -1.5f;
    layer.UpdateFade();
    assert(!layer.opacity && layer.fade == BackgroundBase::kHidden);
    assert(layer.details[0].vertices[2].color == 0x00ffffff);
}

static void TestShadow(BGCommon& layer) {
    BackgroundManager manager;
    CEffectSprite sprite = layer.tiles[0];
    sprite.ResetTransform();
    sprite.SetColor(0xffffffff);
    manager.TransformShadow(sprite);
    assert(sprite.vertices[0].color == 0xffffffff);
    manager.layers.push_back(&layer);
    manager.TransformShadow(sprite);
    assert(sprite.vertices[0].color == 0x80000000 && sprite.vertices[3].color == 0x80000000);
    assert(sprite.transformed[0].x == sprite.corners[0].x && sprite.transformed[0].z != 0);
    manager.layers.pop_back(); // The layer belongs to the caller.
}

static void TestNumberedTiles() {
    g_MissingTile = 7;
    {
        BGCommon layer(1, 0, 0);
        assert(g_Paths.size() == 30);
        assert(g_Paths[0] == "data/background/BG01/0000_00.bmp");
        assert(g_Paths[29] == "data/background/BG01/0000_29.bmp");
        assert(!layer.tile_textures[7] && !layer.tiles[7].texture);
        assert(layer.tiles[6].corners[0].x == -700 && layer.tiles[6].corners[0].y == -604);
        g_CheckTiles = true;
        TestDrawing(layer);
        g_CheckTiles = false;
        TestFading(layer);
        TestShadow(layer);
    }
    assert(g_Released.size() == 30 && g_Released[0] == 41);
    assert(g_Released[1] == 1 && g_Released[8] == 9 && g_Released.back() == 30);
}

static void TestGridTiles() {
    g_MissingTile = -1;
    g_Paths.clear();
    {
        BGCommon layer(31, 86, 1);
        assert(g_Paths.size() == 30);
        assert(g_Paths[0] == "data/background/BG31/0000[01][01].bmp");
        assert(g_Paths[29] == "data/background/BG31/0000[05][06].bmp");
        assert(layer.tiles[0].corners[0].y == -946);
    }
    g_Paths.clear();
    g_LargeImage = true;
    BGCommon layer(32, 86, 1);
    assert(g_Paths.size() == 1);
    assert(layer.tiles.size() == 30 && !layer.tile_textures[1]);
    assert(layer.tiles[0].corners[3].x == 580 && layer.tiles[0].corners[3].y == 14);
}

static void TestAnimatedStrips() {
    g_Paths.clear();
    g_LargeImage = false;
    BG02 layer;
    assert(!layer.frame && g_Paths.size() == 78);
    assert(g_Paths[30] == "data/background/BG02/left/a00.bmp");
    assert(g_Paths[31] == "data/background/BG02/center/b00.bmp");
    assert(g_Paths[77] == "data/background/BG02/right/c15.bmp");
    layer.offset.x = 8;
    layer.offset.y = 10;
    for (int tick = 0; tick <= 96; ++tick) {
        g_Drawn.clear();
        layer.DrawBack();
        unsigned int first = 31 + 3 * (tick % 96 / 6);
        assert(g_Drawn.size() >= 3);
        size_t start = g_Drawn.size() - 3;
        for (int strip = 0; strip < 3; ++strip) {
            assert(g_Drawn[start + strip] == first + strip);
        }
        assert(layer.details[first - 31].transformed[0].x == -324);
        assert(layer.details[first - 30].transformed[0].y == -472);
        assert(layer.details[first - 29].transformed[0].y == -462);
        layer.Update();
    }
    assert(g_Renderer.state.filter == kFilterPoint && g_Renderer.state.blend == kBlendAlpha);
}

static void TestScrollingRows() {
    g_Paths.clear();
    g_Drawn.clear();
    BG33 layer;
    assert(!layer.frame && g_Paths.size() == 26);
    assert(g_Paths[23] == "data/background/BG33/0000[04][06].bmp");
    layer.offset.x = 700;
    layer.offset.y = 860;
    layer.frame = 1023;
    layer.DrawBack();
    assert(g_Drawn.size() == 12);
    assert(g_Drawn[0] == 19 && g_Drawn[3] == 1 && g_Drawn[6] == 7);
    assert(g_Drawn[9] == 26 && g_Drawn[10] == 26 && g_Drawn[11] == 25);
    // The wrapping row reuses the initial six quads before visibility culling.
    assert(layer.tiles[18].transformed[0].y == 769 && layer.tiles[0].transformed[0].y == 1);
    assert(layer.details[1].transformed[0].x == 700);
    layer.Update();
    g_Drawn.clear();
    layer.DrawBack();
    assert(!layer.frame && g_Drawn.size() == 9 && g_Drawn[0] == 1);
    assert(layer.tiles[0].transformed[0].y == 1024);
    assert(g_AddressU == D3DTADDRESS_WRAP && g_AddressV == D3DTADDRESS_WRAP);
}

static void TestStackedRows() {
    g_Paths.clear();
    BG34 layer;
    assert(!layer.frame && g_Paths.size() == 94);
    assert(g_Paths[58] == "data/background/BG34/0000[05][06].bmp");
    assert(g_Paths[59] == "data/background/BG34/0001[05][06].bmp");
    assert(g_Paths[64] == "data/background/BG34/object/objectFa000.bmp");
    assert(g_Paths[93] == "data/background/BG34/object/objectFa029.bmp");
    assert(layer.tiles[0].texture == 1 && layer.tiles[30].texture == 2);
    assert(layer.tiles[0].corners[0].y == -2316 && layer.tiles[30].corners[0].y == -1116);
    layer.offset.x = 700;

    // The lowermost detail fades as the stage rises.
    const int height[] = {0, 50, 51, 176, 177};
    const unsigned int alpha[] = {255, 255, 253, 3, 0};
    for (int i = 0; i < 5; ++i) {
        layer.offset.y = float(height[i]);
        g_Drawn.clear();
        layer.DrawBack();
        assert((layer.details[0].vertices[0].color >> 24) == alpha[i]);
        assert(layer.details[2].vertices[3].color == 0x80ffffff);
        assert(g_Drawn.size() >= 7);
        size_t start = g_Drawn.size() - 7;
        assert(g_Drawn[start] == 63 && g_Drawn[start + 1] == 63);
        assert(g_Drawn[start + 2] == 65 + i / 2);
        assert(g_Drawn[start + 3] == 62 && g_Drawn[start + 5] == 61);
        layer.Update();
    }

    layer.frame = 59;
    layer.offset.y = 2401;
    g_Drawn.clear();
    layer.DrawBack();
    assert(g_Drawn[g_Drawn.size() - 5] == 94);
    layer.Update();
    layer.DrawBack();
    assert(g_Drawn[g_Drawn.size() - 5] == 65);
    layer.DrawFront();
    assert(g_Drawn.back() == 64);
    assert(layer.details[3].transformed[0].y == 1201 - 128 * 3);
    assert(!g_Renderer.state.depth_test && !g_Renderer.state.depth_write);
    assert(g_Renderer.state.depth_func == D3DCMP_ALWAYS);
    assert(g_Renderer.state.filter == kFilterPoint && g_Renderer.state.blend == kBlendAlpha);
    assert(g_AddressU == D3DTADDRESS_WRAP && g_AddressV == D3DTADDRESS_WRAP);

    CEffectSprite shadow = layer.tiles[0];
    shadow.ResetTransform();
    layer.TransformShadow(shadow);
    assert(!shadow.vertices[0].color && !shadow.vertices[3].color);
}

static void TestCloudStrip() {
    g_Paths.clear();
    g_Drawn.clear();
    g_LargeImage = false;
    BG04 layer;
    assert(g_Paths.size() == 31 && g_Paths[30] == "data/background/BG04/cloud2.bmp");
    assert(layer.details[0].corners[0].x == -320 && layer.details[0].corners[3].y == 112);
    layer.Update();
    layer.DrawFront();
    assert(layer.details[0].vertices[0].u == 0.25f / 256);
    assert(g_Drawn.size() == 1 && g_Drawn[0] == 31);
    assert(g_AddressV == D3DTADDRESS_WRAP && g_Renderer.state.filter == kFilterPoint);
}

static void TestWeatherSpeed() {
    g_Paths.clear();
    g_Drawn.clear();
    BG12 layer;
    const int weather[] = {0, 10, 11, 13, 14};
    const int frames[] = {1, 5, 9, 20, 20};
    for (int i = 0; i < 5; ++i) {
        g_WeatherId = weather[i];
        layer.Update();
        assert(layer.frame == frames[i]);
    }
    layer.DrawBack();
    assert(g_Drawn.size() >= 2);
    assert(g_Drawn[g_Drawn.size() - 2] == 31 && g_Drawn.back() == 32);
    assert(g_Renderer.state.filter == kFilterPoint);
}

static void TestAdditiveLayers() {
    g_Paths.clear();
    g_Drawn.clear();
    BG16 layer;
    assert(layer.details.size() == 4 && layer.detail_textures[3] == 34);
    layer.Update();
    layer.DrawMiddle();
    assert(g_Drawn.size() == 6 && g_Drawn[0] == 31 && g_Drawn[1] == 32);
    for (int i = 2; i < 6; ++i) {
        assert(g_Drawn[i] == 34);
    }
    assert(g_Renderer.state.blend == kBlendAlpha && g_Renderer.state.filter == kFilterPoint);
    layer.DrawFront();
    assert(g_Drawn.size() == 8 && g_Drawn[6] == 33 && g_Drawn[7] == 33);
    assert(g_FirstWidth == -g_LastWidth && g_FirstWidth > 0);
    assert(!g_Renderer.state.depth_test && !g_Renderer.state.depth_write);
    assert(g_Renderer.state.depth_func == D3DCMP_ALWAYS && g_AddressU == D3DTADDRESS_WRAP);
    assert(g_Renderer.state.blend == kBlendAlpha && g_Renderer.state.filter == kFilterPoint);

    CEffectSprite& sprite = layer.details[0];
    sprite.ResetTransform();
    layer.TransformShadow(sprite);
    assert(sprite.vertices[2].color == 0x40ffffff);
}

static void TestSkyLayers() {
    g_Paths.clear();
    g_Drawn.clear();
    {
        BG36 layer;
        assert(g_Paths.size() == 34 && g_Paths[32] == "data/background/BG36/clowd_l.bmp");
        assert(layer.frame == 0 && layer.clouds.large_x == -400 && layer.clouds.small_x == -300);
        layer.clouds.large_x = -1198.5f;
        layer.clouds.small_x = -799;
        layer.Update();
        assert(layer.frame == 1 && layer.clouds.large_x == -1200 && layer.clouds.small_x == -800);
        layer.Update();
        assert(layer.frame == 2 && layer.clouds.large_x == 800 && layer.clouds.small_x == 800);
        layer.DrawBack();
        assert(g_Fills.size() == 1 && g_Fills[0].color == 0xff7ecef4);
        assert(g_Drawn.size() >= 4 && g_Drawn[0] == 33 && g_Drawn[1] == 34);
        assert(g_Drawn[g_Drawn.size() - 2] == 31 && g_Drawn.back() == 32);
    }

    g_Paths.clear();
    g_Drawn.clear();
    g_Fills.clear();
    {
        BG37 layer;
        assert(g_Paths.size() == 33 && !layer.detail_textures[1]);
        layer.Update();
        layer.DrawBack();
        assert(g_Drawn.front() == 32 && g_Drawn.back() == 31);
    }

    g_Paths.clear();
    g_Drawn.clear();
    g_Fills.clear();
    BG38 layer;
    layer.Update();
    assert(!layer.frame && layer.clouds.large_x == -401.5f && layer.clouds.small_x == -301);
    layer.tint.x = 0.5f;
    layer.tint.y = -0.5f;
    layer.tint.z = 1;
    layer.DrawBack();
    assert(g_Fills.size() == 2 && g_Fills[0].color == 0xfffd4fff);
    assert(g_Fills[1].color == 0xffff62ff);
    assert(g_Fills[0].bottom == 77.5f && g_Fills[1].top == g_Fills[0].bottom);
    assert(g_Fills[1].bottom == 479.5f);
    assert(g_Drawn.size() >= 2 && g_Drawn[g_Drawn.size() - 2] == 31 && g_Drawn.back() == 32);
    assert(g_Renderer.state.filter == kFilterPoint);
}

static void TestOverlay() {
    g_Passes.clear();
    g_EffectStep = 0;
    BackgroundManager manager;
    manager.Reset();
    manager.DrawBack();
    manager.DrawMiddle();
    manager.DrawFront();
    assert(g_Passes.size() == 4 && g_Passes[0] == 0 && g_Passes[1] == -2);
    assert(g_Passes[2] == -1 && g_Passes[3] == 1 && !g_EffectStep);

    manager.visibility = 127;
    manager.textures[1] = 57;
    manager.DrawBack();
    assert(g_EffectStep == 8);
    assert(g_TextureManager.bound[0] == 57 && g_TextureManager.bound[1] == 57);
    assert(manager.vertices[0].x == -0.5f && manager.vertices[3].y == 479.5f);
    assert(manager.vertices[0].u0 == 0 && manager.vertices[3].u0 == 2.5f);
    assert(manager.vertices[0].u1 == 2.8f && manager.vertices[3].u1 == 0.3f);
    assert(manager.vertices[0].color == 0x60ffffff && manager.vertices[3].color == 0x60ffffff);
    manager.visibility_delta = -100;
    manager.Update();
    assert(manager.frame == 1 && manager.visibility == 60 && !manager.visibility_delta);
    assert(g_LastWeather == 21 && manager.u[0] == 0.005f && manager.v[0] == 0.005f);
    manager.Update();
    assert(manager.visibility == 70 && g_LastWeather == g_WeatherManager->weather);
}

static void RunQueue(BackgroundManager& manager, HANDLE event, LPTHREAD_START_ROUTINE routine) {
    // The worker consumes an auto-reset event. Check it first so a missing
    // signal fails the test before the worker can block.
    DWORD result = WaitForSingleObject(event, 0);
    assert(result == WAIT_OBJECT_0);
    BOOL signaled = SetEvent(event);
    assert(signaled);
    g_StopWorker = true;
    result = routine(&manager);
    assert(result == 0 && !g_StopWorker && !manager.running);
    manager.running = true;
}

static void TestStageChange() {
    g_Paths.clear();
    g_Drawn.clear();
    g_Released.clear();
    g_LargeImage = false;
    g_WeatherId = 0;
    g_Weather.strength = 0.5f;
    g_Weather.tint.x = 0.2f;
    g_Weather.tint.y = -0.1f;
    g_Weather.tint.z = 0.6f;

    BackgroundManager manager;
    manager.Reset();
    DWORD signal = WaitForSingleObject(manager.release_ready, 0);
    assert(signal == WAIT_OBJECT_0);
    assert(!manager.frame && manager.visibility == 255 && manager.layers.empty());

    // The very first request loads immediately, even with asynchronous set.
    manager.ChangeStage(2, 4, true);
    assert(manager.requests.empty() && manager.layers.size() == 1);
    assert(manager.layers.front()->fade == BackgroundBase::kVisible);
    assert(g_StageId == 2 && g_Progress.stages.count(2) == 1);
    assert(g_Paths.size() == 78);
    manager.ChangeStage(12, 4, true);
    assert(manager.requests.size() == 1 && manager.requests.front().opacity_step == 0.25f);
    assert(g_StageId == 12 && g_Progress.stages.count(12) == 1);
    assert(g_Paths.size() == 78);
    RunQueue(manager, manager.load_ready, g_LoadEntry);
    assert(manager.requests.empty() && manager.layers.size() == 2);
    BackgroundBase* old_layer = manager.layers.front();
    BackgroundBase* new_layer = manager.layers.back();
    assert(old_layer->fade == BackgroundBase::kDisappearing && old_layer->opacity_step == -0.01f);
    assert(new_layer->fade == BackgroundBase::kAppearing && new_layer->opacity == 0);
    assert(new_layer->details[0].vertices[0].color == 0x00ffffff);

    manager.offset.x = 75;
    manager.tint.z = 0.4f;
    manager.Update();
    assert(old_layer->opacity == 0.99f && new_layer->opacity == 0.25f);
    assert(manager.tint.x == 0.01f && manager.tint.y == -0.01f && manager.tint.z == 0.4f);
    assert(old_layer->offset.x == 75 && new_layer->offset.x == 75);
    assert(old_layer->tint.y == manager.tint.y && new_layer->tint.z == manager.tint.z);
    manager.DrawBack();
    assert(!g_Drawn.empty());

    old_layer->opacity = 0.01f;
    manager.Update();
    assert(manager.retiring.size() == 1 && manager.retiring.front() == old_layer);
    assert(manager.layers.size() == 1 && manager.layers.front() == new_layer);
    assert(g_Released.empty());
    RunQueue(manager, manager.release_ready, g_ReleaseEntry);
    assert(manager.retiring.empty() && g_Released.size() == 78);
    manager.Update();
    manager.Update();
    assert(new_layer->fade == BackgroundBase::kVisible && new_layer->opacity == 1);

    manager.ChangeStage(7, 0, true);
    assert(manager.requests.empty() && manager.layers.size() == 2);
    assert(g_Paths.back() == "data/background/BG00/0000_29.bmp");
    assert(manager.layers.back()->fade == BackgroundBase::kVisible);
    manager.Reset();
    assert(!manager.frame && manager.offset.x == 0 && manager.tint.z == 0);
    assert(manager.layers.empty() && manager.retiring.size() == 2);
    RunQueue(manager, manager.release_ready, g_ReleaseEntry);
    assert(g_Released.size() == g_Paths.size());
}

int main() {
    assert(g_WeatherManager == &g_Weather);
    SetUpCamera();
    SetUpEffect();
    TestNumberedTiles();
    TestGridTiles();
    TestAnimatedStrips();
    TestScrollingRows();
    TestStackedRows();
    TestCloudStrip();
    TestWeatherSpeed();
    TestAdditiveLayers();
    TestSkyLayers();
    TestOverlay();
    TestStageChange();
    assert(g_EffectReleases == 3);
    g_WeatherManager = 0;
    return 0;
}
