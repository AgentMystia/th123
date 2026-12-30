// Use the SDK's C interface to install a device that records calls without creating a window.
#define CINTERFACE
#include "graphics/device.h"
#include "graphics/design_elements.h"
#include "graphics/fade.h"
#include "graphics/gage.h"
#include "graphics/tile.h"
#include "graphics/renderer.h"
#include "graphics/sprite.h"

#define TH123_TEST_TEXTURE_BIND
#include "device_log.h"
#include "lifecycle_checks.h"

#include <assert.h>
#include <math.h>
#include <string.h>

static IDirect3DTexture9 g_DesignTextures[2];
static int g_Released[5];
static int g_ReleaseCount;

// The synthetic sheet is shared by the sprite, tile, gauge and digit tests.
static TextureHandle g_Atlas;
static IDirect3DSurface9 g_Surface;

static HRESULT WINAPI GetSurface(IDirect3DTexture9* texture, UINT level,
                                 IDirect3DSurface9** surface) {
    assert(texture == &g_TestTexture && level == 0);
    *surface = &g_Surface;
    return D3D_OK;
}

static HRESULT WINAPI Describe(IDirect3DSurface9* surface, D3DSURFACE_DESC* desc) {
    assert(surface == &g_Surface);
    desc->Width = 128;
    desc->Height = 64;
    return D3D_OK;
}

static ULONG WINAPI ReleaseSurface(IDirect3DSurface9* surface) {
    assert(surface == &g_Surface);
    return 0;
}

static void AttachAtlas() {
    static IDirect3DSurface9Vtbl surface;
    surface.GetDesc = Describe;
    surface.Release = ReleaseSurface;
    g_Surface.lpVtbl = &surface;
    static IDirect3DTexture9Vtbl texture;
    texture.GetSurfaceLevel = GetSurface;
    g_TestTexture.lpVtbl = &texture;

    g_Atlas.parts.index = 0;
    g_Atlas.parts.generation = 7;
    CHandleManager<IDirect3DTexture9*>& handles = g_TextureManager.handles;
    handles.storage.push_back(&g_TestTexture);
    handles.entries.push_back(&handles.storage.back());
    handles.generations.push_back(g_Atlas.parts.generation);
}

static void TestTextureBinding() {
    const unsigned int last = CTextureManager::kStageCount - 1;
    int binds = g_Log.binds;
    int unbinds = g_Log.unbinds;
    g_TextureManager.Bind(g_Atlas, last);
    assert(g_Log.binds == binds + 1 && g_Log.texture_stage == last);
    assert(g_TextureManager.bound[last] == g_Atlas && !g_TextureManager.bound[0]);
    g_TextureManager.Bind(g_Atlas, last);
    assert(g_Log.binds == binds + 1);
    g_TextureManager.Bind(g_Atlas);
    assert(g_Log.binds == binds + 2 && g_Log.texture_stage == 0);
    g_TextureManager.Bind(0, last);
    g_TextureManager.Bind(0, last);
    assert(g_Log.unbinds == unbinds + 2 && g_Log.texture_stage == last);
    assert(!g_TextureManager.bound[last] && g_TextureManager.bound[0] == g_Atlas);
    g_TextureManager.Bind(0);
    assert(g_Log.unbinds == unbinds + 3 && !g_TextureManager.bound[0]);
}

static DWORD WINAPI TryLock(void*) {
    if (!TryEnterCriticalSection(&g_GraphicsDevice.lock.section)) {
        return 0;
    }
    g_GraphicsDevice.lock.Leave();
    return 1;
}

static bool DeviceAvailable() {
    // A critical section is recursive, so probe it from a different thread.
    HANDLE thread = CreateThread(0, 0, TryLock, 0, 0, 0);
    assert(thread);
    assert(WaitForSingleObject(thread, INFINITE) == WAIT_OBJECT_0);
    DWORD result;
    assert(GetExitCodeThread(thread, &result));
    CloseHandle(thread);
    return result != 0;
}

static void TestFrame() {
    g_Log.begin_result = D3DERR_DEVICELOST;
    assert(!g_Renderer.BeginScene());
    assert(DeviceAvailable());
    g_Log.begin_result = D3D_OK;
    assert(g_Renderer.BeginScene());
    assert(!DeviceAvailable());
    g_Renderer.clear_color = 0xff123456;
    g_Renderer.Clear();
    assert(g_Log.clear_flags == (D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER));
    assert(g_Log.clear_color == 0xff123456);
    g_Renderer.EndScene();
    assert(DeviceAvailable());
    assert(g_Log.begins == 2 && g_Log.ends == 1);

    assert(!CRenderer::Present() && g_Log.presents == 0);
    g_Renderer.present_pending = true;
    g_Log.present_result = D3DERR_WASSTILLDRAWING;
    assert(!CRenderer::Present());
    assert(g_Renderer.present_pending && DeviceAvailable());
    g_Log.present_result = D3D_OK;
    assert(CRenderer::Present());
    assert(!g_Renderer.present_pending && DeviceAvailable());
    assert(!CRenderer::Present() && g_Log.presents == 2);
}

static void TestBlendTransitions() {
    const DWORD expected[][3] = {
        {0, 0, 0},
        {D3DBLENDOP_ADD, D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA},
        {D3DBLENDOP_ADD, D3DBLEND_SRCALPHA, D3DBLEND_ONE},
        {D3DBLENDOP_REVSUBTRACT, D3DBLEND_SRCALPHA, D3DBLEND_ONE},
        {D3DBLENDOP_ADD, D3DBLEND_ZERO, D3DBLEND_SRCCOLOR}
    };
    const D3DRENDERSTATETYPE keys[] = {D3DRS_BLENDOP, D3DRS_SRCBLEND, D3DRS_DESTBLEND};
    for (int from = kBlendUnknown; from <= kBlendMultiply; ++from) {
        for (int to = kBlendAlpha; to <= kBlendMultiply; ++to) {
            g_Renderer.state.blend = kBlendUnknown;
            g_Renderer.SetBlendMode(BlendMode(from));
            g_Log.state_writes = 0;
            g_Renderer.SetBlendMode(BlendMode(to));
            int changes = 0;
            for (int i = 0; i < 3; ++i) {
                assert(g_Log.states[keys[i]] == expected[to][i]);
                changes += expected[from][i] != expected[to][i];
            }
            assert(g_Log.state_writes == changes);
            assert(g_Renderer.state.blend == to);
        }
    }
}

static void TestDepthAndStencil() {
    g_Renderer.SetDepth(false, true);
    g_Renderer.SetDepthFunc(D3DCMP_LESS);
    g_Renderer.SetStencil(kStencilClear, 11);
    assert(g_Log.clear_flags == D3DCLEAR_STENCIL && g_Log.clear_stencil == 11);
    g_Renderer.SetStencil(kStencilEnable, 1);
    assert(g_Log.states[D3DRS_STENCILENABLE]);
    assert(g_Log.states[D3DRS_ZENABLE] && !g_Log.states[D3DRS_ZWRITEENABLE]);
    assert(g_Log.states[D3DRS_ZFUNC] == D3DCMP_NEVER);
    g_Renderer.SetStencil(kStencilWrite, 7);
    assert(g_Log.states[D3DRS_STENCILFUNC] == D3DCMP_ALWAYS);
    assert(g_Log.states[D3DRS_STENCILREF] == 7);
    assert(g_Log.states[D3DRS_STENCILZFAIL] == D3DSTENCILOP_REPLACE);
    g_Renderer.SetStencil(kStencilTest, 4);
    assert(g_Log.states[D3DRS_STENCILFUNC] == D3DCMP_GREATER);
    assert(g_Log.states[D3DRS_STENCILREF] == 4);
    assert(!g_Log.states[D3DRS_ZENABLE] && g_Log.states[D3DRS_ZWRITEENABLE]);
    assert(g_Log.states[D3DRS_ZFUNC] == D3DCMP_LESS);
    g_Renderer.SetStencil(kStencilEnable, 0);
    assert(!g_Log.states[D3DRS_STENCILENABLE]);
}

static void TestReset() {
    g_Renderer.SetFilterMode(kFilterPoint);
    g_Renderer.SetFilterMode(kFilterPoint);
    assert(g_Log.sampler_writes == 3);
    g_Renderer.SetFilterMode(kFilterLinear);
    g_Renderer.SetBlendMode(kBlendSubtract);
    g_Renderer.SetAlpha(true, true);
    g_Renderer.SetDepth(true, false);
    g_Renderer.SetDepthFunc(D3DCMP_LESSEQUAL);
    g_Renderer.SetCullMode(D3DCULL_CW);
    for (int i = 0; i < CTextureManager::kStageCount; ++i) {
        g_TextureManager.bound[i] = i + 1;
    }
    const int unbinds = g_Log.unbinds;
    g_Renderer.OnDeviceLost();
    assert(g_Log.unbinds == unbinds + 1 && g_Log.texture_stage == 0);
    assert(!g_TextureManager.bound[0] && g_TextureManager.bound[1] == 2);
    g_Renderer.present_pending = true;
    memset(g_Log.states, 0, sizeof(g_Log.states));
    memset(g_Log.sampler, 0, sizeof(g_Log.sampler));
    g_Renderer.OnDeviceReset();
    assert(g_Log.unbinds == unbinds + 1 + CTextureManager::kStageCount);
    assert(!g_Renderer.present_pending);
    for (int i = 0; i < CTextureManager::kStageCount; ++i) {
        assert(!g_TextureManager.bound[i]);
    }
    assert(g_Log.states[D3DRS_ALPHABLENDENABLE] && g_Log.states[D3DRS_ALPHATESTENABLE]);
    assert(g_Log.states[D3DRS_ALPHAREF] == 1);
    assert(g_Log.states[D3DRS_ALPHAFUNC] == D3DCMP_GREATEREQUAL);
    assert(g_Log.states[D3DRS_ZENABLE] && !g_Log.states[D3DRS_ZWRITEENABLE]);
    assert(g_Log.states[D3DRS_ZFUNC] == D3DCMP_LESSEQUAL);
    assert(g_Log.states[D3DRS_BLENDOP] == D3DBLENDOP_REVSUBTRACT);
    assert(g_Log.states[D3DRS_CULLMODE] == D3DCULL_CW);
    assert(g_Log.states[D3DRS_STENCILMASK] == 0xff);
    assert(g_Log.sampler[D3DSAMP_MAGFILTER] == D3DTEXF_LINEAR);
    assert(g_Log.sampler[D3DSAMP_MINFILTER] == D3DTEXF_LINEAR);
    assert(g_Log.sampler[D3DSAMP_MIPFILTER] == D3DTEXF_LINEAR);
    assert(g_Log.clear_flags == D3DCLEAR_STENCIL && g_Log.clear_stencil == 0);
}

static void TestPrimitives() {
    RECT rect = {1, 2, 5, 8};
    const D3DCOLOR color = 0x80ee9933;
    g_Log.draw_count = 0;
    g_Renderer.DrawRect(rect, color, false);
    assert(g_Log.draw_count == 4);
    for (int i = 0; i < 4; ++i) {
        const DrawCall& line = g_Log.draws[i];
        assert(line.type == D3DPT_LINELIST && line.count == 1);
        assert(line.fvf == (D3DFVF_XYZRHW | D3DFVF_DIFFUSE) && line.stride == 20);
        assert(line.vertices[0].color == color && line.vertices[1].color == color);
        assert(line.vertices[0].z == 0 && line.vertices[1].rhw == 1);
    }
    assert(g_Log.draws[0].vertices[0].x == 0.5f && g_Log.draws[0].vertices[1].y == 7.5f);
    assert(g_Log.draws[3].vertices[0].y == 7.5f && g_Log.draws[3].vertices[1].x == 4.5f);

    g_Renderer.DrawRect(rect, color, true);
    assert(g_Log.draw_count == 5);
    const DrawCall& quad = g_Log.draws[4];
    assert(quad.type == D3DPT_TRIANGLESTRIP && quad.count == 2 && !quad.texture);
    assert(quad.vertices[0].x == 0.5f && quad.vertices[0].y == 1.5f);
    assert(quad.vertices[3].x == 4.5f && quad.vertices[3].y == 7.5f);
    assert(quad.vertices[2].color == color && quad.vertices[2].z == 0.5f);
}

static void TestFade() {
    CFade fade;
    int begins = g_Log.begins;
    int ends = g_Log.ends;
    g_Log.draw_count = 0;
    assert(fade.Initialize() && !fade.frame && !fade.color);
    assert(fade.Update() && fade.Draw() && g_Log.begins == begins);

    fade.color = 0x00112233;
    assert(!fade.FadeOut() && fade.frame == 1);
    g_Log.begin_result = D3DERR_DEVICELOST;
    assert(!fade.Draw() && !g_Log.draw_count && g_Log.ends == ends);
    g_Log.begin_result = D3D_OK;
    assert(fade.Draw() && g_Log.draw_count == 1);
    const DrawCall& first = g_Log.draws[0];
    assert(first.vertices[0].color == 0x04112233);
    assert(first.vertices[0].x == -0.5f && first.vertices[0].y == -0.5f);
    assert(first.vertices[3].x == 639.5f && first.vertices[3].y == 479.5f);

    for (int i = 2; i <= 60; ++i) {
        assert(!fade.FadeOut() && fade.frame == i);
    }
    assert(fade.FadeOut() && fade.frame == 60);
    assert(fade.Draw() && g_Log.draws[1].vertices[0].color == 0xff112233);
    for (int i = 61; i <= 90; ++i) {
        assert(fade.Update() && fade.frame == i);
    }
    assert(fade.Draw() && g_Log.draws[2].vertices[0].color == 0x7f112233);
    assert(!fade.FadeOut() && fade.frame == 31);
    for (int i = 32; i <= 120; ++i) {
        assert(fade.Update() && fade.frame == i);
    }
    assert(fade.Draw() && g_Log.draws[3].vertices[0].color == 0x00112233);
    assert(fade.Update() && !fade.frame && !fade.color);
    assert(g_Log.begins == begins + 5 && g_Log.ends == ends + 4);
}

static void TestSprite() {
    CSpriteEx sprite;
    assert(!sprite.texture);
    sprite.SetTexture(g_Atlas, 16, 8, 32, 16);
    assert(sprite.corners[0].x == 0 && sprite.corners[0].y == 0);
    assert(sprite.corners[3].x == 32 && sprite.corners[3].y == 16);
    sprite.SetTexture(g_Atlas, 16, 8, 32, 16, 6, 4);
    assert(sprite.vertices[0].u == 0.125f && sprite.vertices[0].v == 0.125f);
    assert(sprite.vertices[3].u == 0.375f && sprite.vertices[3].v == 0.375f);
    sprite.SetUV(64, 32);
    assert(sprite.vertices[0].u == 0.5f && sprite.vertices[3].v == 0.75f);

    const DWORD colors[] = {0xff801234, 0xffffffff, 0x01020304, 0};
    sprite.SetColors(colors);
    assert(sprite.vertices[2].color == colors[2]);
    sprite.MultiplyColor(0x80773c02);
    for (int i = 0; i < 4; ++i) {
        assert(sprite.vertices[i].color == 0x803b0400);
    }
    sprite.SetColor(0xff00ff00);

    sprite.ResetTransform();
    assert(sprite.transformed[0].x == -6 && sprite.transformed[0].y == -4);
    assert(sprite.transformed[3].x == 26 && sprite.transformed[3].y == 12);
    sprite.Translate(1, 2, 3);
    sprite.ScaleX(-2);
    sprite.ScaleY(3);
    sprite.ScaleZ(0.5f);
    sprite.Scale(0.5f, 2, 4, 2, -2, 1);
    sprite.CommitTransform();
    sprite.Translate(4, 4, 4);
    sprite.ResetTransform();
    assert(sprite.transformed[0].x == 6);
    assert(sprite.transformed[0].y == -10);
    assert(sprite.transformed[0].z == 3);

    sprite.transformed[0].x = 4;
    sprite.transformed[0].y = 7;
    sprite.transformed[0].z = 10;
    sprite.Rotate(90, 90, 90, 1, 2, 3);
    assert(sprite.transformed[0].x == 8);
    assert(sprite.transformed[0].y == 7);
    assert(sprite.transformed[0].z == 0);

    g_Log.draw_count = 0;
    sprite.Draw();
    assert(g_Log.draw_count == 1);
    const DrawCall& draw = g_Log.draws[0];
    assert(draw.type == D3DPT_TRIANGLESTRIP && draw.count == 2 && draw.texture == g_Atlas);
    assert(draw.stride == 28 && draw.vertices[0].color == 0xff00ff00);
    assert(draw.vertices[0].x == 7.5f && draw.vertices[0].y == 6.5f);
    assert(draw.vertices[0].z == 0.5f && draw.vertices[0].rhw == 1);
    assert(draw.vertices[0].u == 0.5f && draw.vertices[3].v == 0.75f);

    sprite.DrawWorld();
    assert(g_Log.draws[1].fvf == (D3DFVF_XYZW | D3DFVF_DIFFUSE | D3DFVF_TEX1));

    sprite.SetTexture(0, 0, 0, 40, 50, 20, 25);
    assert(!sprite.uv_width && !sprite.uv_height);
    assert(sprite.corners[3].x == 20 && sprite.corners[3].y == 25);
}

static void TestBasicSprite() {
    g_Log.draw_count = 0;
    g_Log.binds = 0;
    g_TextureManager.bound[0] = 0;
    CSprite sprite;
    sprite.SetTexture(g_Atlas, 16, 8, 32, 16);
    assert(sprite.transform.origin.x == 0 && sprite.transform.origin.y == 0);
    sprite.SetTexture(g_Atlas, 16, 8, 32, 16, 2, 4);
    assert(sprite.vertices[0].u == 0.125f && sprite.vertices[3].v == 0.375f);
    assert(sprite.transform.scale.x == 1 && sprite.transform.scale.y == 1);
    assert(sprite.transform.rotation == 0);

    sprite.transform.scale.x = 2;
    sprite.transform.scale.y = 0.5f;
    sprite.Draw(10, 20);
    const DrawCall& screen = g_Log.draws[0];
    assert(screen.vertices[0].x == 5.5f && screen.vertices[0].y == 17.5f);
    assert(screen.vertices[3].x == 69.5f && screen.vertices[3].y == 25.5f);
    assert(screen.vertices[2].z == 0.5f && screen.vertices[2].rhw == 1);
    assert(g_Log.binds == 1 && g_TextureManager.bound[0] == g_Atlas);

    sprite.transform.rotation = 90;
    sprite.DrawWorld(10, 20);
    const DrawCall& world = g_Log.draws[1];
    assert(world.vertices[0].x == 12.5f && world.vertices[0].y == 15.5f);
    assert(world.fvf == (D3DFVF_XYZW | D3DFVF_DIFFUSE | D3DFVF_TEX1));
    assert(g_Log.binds == 1);

    sprite.Draw(0, 0, 45, 30);
    const DrawCall& rect = g_Log.draws[2];
    assert(rect.vertices[0].x == -0.5f && rect.vertices[3].y == 29.5f);
}

static void TestTile() {
    CTile tile;
    tile.SetTexture(g_Atlas, 16, 8, 32, 16);
    assert(tile.width == 32 && tile.height == 16);
    assert(tile.uv_origin.x == 0.125f && tile.uv_origin.y == 0.125f);
    assert(tile.uv_step.x == 0.25f && tile.uv_step.y == 0.25f);
    for (int i = 0; i < 4; ++i) {
        assert(tile.vertices[i].color == 0xffffffff);
        assert(tile.vertices[i].z == 0.5f && tile.vertices[i].rhw == 1);
    }

    g_Log.draw_count = g_Log.binds = 0;
    g_TextureManager.bound[0] = 0;
    tile.SetTexture(g_Atlas, 16, 8, 32, 16, 2, 4);
    tile.transform.scale.x = 2;
    tile.transform.scale.y = 0.5f;
    tile.Draw(10, 20, 2, 1);
    assert(g_Log.draw_count == 1 && g_Log.binds == 1);
    const DrawCall& cell = g_Log.draws[0];
    assert(cell.texture == g_Atlas && cell.stride == sizeof(SpriteVertex));
    assert(cell.type == D3DPT_TRIANGLESTRIP && cell.count == 2);
    assert(cell.fvf == (D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1));
    assert(cell.vertices[0].x == 5.5f && cell.vertices[0].y == 17.5f);
    assert(cell.vertices[3].x == 69.5f && cell.vertices[3].y == 25.5f);
    assert(cell.vertices[0].u == 0.625f && cell.vertices[0].v == 0.375f);
    assert(cell.vertices[3].u == 0.875f && cell.vertices[3].v == 0.625f);

    // Out-of-range cells leave the UVs unclamped for the sampler.
    tile.transform.rotation = 90;
    tile.Draw(10, 20, -1, 4);
    assert(g_Log.draw_count == 2 && g_Log.binds == 1);
    const DrawCall& rotated = g_Log.draws[1];
    assert(rotated.vertices[0].x == 12.5f && rotated.vertices[0].y == 15.5f);
    assert(rotated.vertices[3].x == 4.5f && rotated.vertices[3].y == 79.5f);
    assert(rotated.vertices[0].u == -0.125f && rotated.vertices[0].v == 1.125f);

    tile.texture = 0;
    int unbinds = g_Log.unbinds;
    tile.Draw(10, 20, 0, 0);
    assert(!g_TextureManager.bound[0] && g_Log.unbinds == unbinds + 1);
    assert(g_Log.draw_count == 3);
}

static void TestGage() {
    short resource = -5;
    int health = 10;
    CGage gage;
    g_Log.draw_count = 0;
    gage.Draw(10.5f, 20.5f);
    assert(!g_Log.draw_count);

    gage.Bind(&resource, -10, 10);
    assert(gage.value->Fraction() == 0.25f);
    gage.Bind(&health, 10, 110);
    assert(gage.value->Fraction() == 0.0f);
    gage.uv_width = 0.25f;
    gage.uv_height = 0.25f;
    gage.SetTexture(g_Atlas, 0, 0, 32, 16);
    gage.direction = CGage::kFromRight;
    gage.Draw(10.5f, 20.5f);
    assert(!g_Log.draw_count);

    health = 35;
    gage.Draw(10.5f, 20.5f);
    assert(gage.vertices[0].x == 34 && gage.vertices[3].x == 42);
    assert(gage.vertices[0].u == 0.1875f && gage.vertices[1].u == 0.25f);

    gage.direction = CGage::kFromLeft;
    gage.Draw(10.5f, 20.5f);
    assert(gage.vertices[0].x == 10 && gage.vertices[3].x == 18);
    assert(gage.vertices[0].u == 0.1875f && gage.vertices[1].u == 0.25f);

    gage.direction = CGage::kFromBottom;
    gage.Draw(10.5f, 20.5f);
    assert(gage.vertices[0].y == 32 && gage.vertices[3].y == 36);
    assert(gage.vertices[0].v == 0.1875f && gage.vertices[2].v == 0.25f);

    health = 120;
    gage.Draw(10.5f, 20.5f);
    assert(gage.vertices[0].y == 20 && gage.vertices[3].y == 36);
    assert(g_Log.draw_count == 4);
}

// Supply the file and texture boundaries. All container operations run in game code.
void CDesignBase::Load(const char*) {
    assert(false);
}

static ULONG WINAPI DropDesignTexture(IDirect3DTexture9* texture) {
    assert(g_ReleaseCount < 5);
    assert(texture == &g_DesignTextures[0] || texture == &g_DesignTextures[1]);
    g_Released[g_ReleaseCount++] = texture == &g_DesignTextures[0] ? 17 : 18;
    return 0;
}

static TextureHandle AddDesignTexture(unsigned index, unsigned generation) {
    static IDirect3DTexture9Vtbl vtable;
    vtable.Release = DropDesignTexture;
    IDirect3DTexture9* texture = &g_DesignTextures[index - 17];
    texture->lpVtbl = &vtable;

    CHandleManager<IDirect3DTexture9*>& handles = g_TextureManager.handles;
    handles.storage.push_back(texture);
    handles.entries.resize(index + 1);
    handles.entries[index] = &handles.storage.back();
    handles.generations.resize(index + 1);
    handles.generations[index] = generation;
    return TextureHandle((generation << 16) | index);
}

struct RecordedElement : public CDesignObjectBase {
    explicit RecordedElement(int id) : id(id), color(0), draws(0), x(0), y(0) {}

    virtual ~RecordedElement() {
        assert(g_ReleaseCount < 5);
        g_Released[g_ReleaseCount++] = id;
    }

    virtual void Draw() {
        ++draws;
    }

    virtual void Draw(float dx, float dy) {
        ++draws;
        x = dx;
        y = dy;
    }

    virtual void SetColor(unsigned long value) {
        color = value;
    }

    virtual void SetColors(const unsigned long* values) {
        color = values[id - 1];
    }

    virtual void MultiplyColor(unsigned long value) {
        color *= value;
    }

    int id;
    unsigned long color;
    int draws;
    float x;
    float y;
};

static void TestDesign() {
    CDesignBase design;
    assert(design.objects.empty() && design.by_id.empty() && design.textures.empty());
    assert(!g_TextureManager.Release(0));
    design.textures.push_back(AddDesignTexture(17, 1));
    design.textures.push_back(AddDesignTexture(18, 2));
    g_TextureManager.bound[1] = design.textures[0];
    g_TextureManager.bound[7] = design.textures[0];
    g_TextureManager.bound[4] = design.textures[1];
    g_TextureManager.bound[0] = 17;
    int unbinds = g_Log.unbinds;
    RecordedElement* elements[3];
    for (int i = 0; i < 3; ++i) {
        elements[i] = new RecordedElement(i + 1);
        design.objects.push_back(elements[i]);
        design.by_id[100 + i] = elements[i];
    }
    design.cursor = design.objects.begin();

    CDesignObjectBase* found = 0;
    design.Find(found, 101);
    assert(found == elements[1]);
    design.Find(found, -1);
    assert(!found);

    design.SetColor(17);
    assert(elements[0]->color == 17 && elements[2]->color == 17);
    const DWORD colors[] = {2, 3, 4, 5};
    design.SetColors(colors);
    design.MultiplyColor(3);
    assert(elements[0]->color == 6 && elements[1]->color == 9 && elements[2]->color == 12);

    design.Draw(101);
    assert(elements[0]->draws == 1 && elements[1]->draws == 1 && elements[2]->draws == 0);
    assert(*design.cursor == elements[2]);
    design.Draw(2.5f, -7);
    assert(elements[2]->x == 2.5f && elements[2]->y == -7 && elements[0]->x == 0);
    assert(design.cursor == design.objects.begin());

    design.Draw(4, 10, 100);
    assert(elements[0]->x == 4 && elements[0]->y == 10 && elements[1]->x == 0);
    design.Draw(999);
    assert(elements[0]->draws == 2 && elements[1]->draws == 2 && elements[2]->draws == 2);
    assert(design.cursor == design.objects.begin());
    design.Draw();
    assert(elements[0]->draws == 3 && elements[1]->draws == 3 && elements[2]->draws == 3);

    design.Clear();
    assert(design.objects.empty() && design.textures.empty());
    assert(design.by_id.size() == 3);
    assert(g_ReleaseCount == 5);
    assert(g_Released[0] == 3 && g_Released[1] == 2 && g_Released[2] == 1);
    assert(g_Released[3] == 17 && g_Released[4] == 18);
    assert(g_Log.unbinds == unbinds + 3);
    assert(!g_TextureManager.bound[1] && !g_TextureManager.bound[7]);
    assert(!g_TextureManager.bound[4] && g_TextureManager.bound[0] == 17);
    CHandleManager<IDirect3DTexture9*>& handles = g_TextureManager.handles;
    assert(!*handles.entries[17] && !*handles.entries[18]);
    assert(!handles.generations[17] && !handles.generations[18]);
    assert(handles.free_slots.size() == 2);
    assert(handles.free_slots.front() == 17 && handles.free_slots.back() == 18);
}

static void CheckGlyph(int index, int id, float x, float y) {
    assert(index < g_Log.draw_count);
    const DrawCall& glyph = g_Log.draws[index];
    assert(glyph.texture == g_Atlas && glyph.vertices[0].color == 0xff557799);
    assert(glyph.vertices[0].u == (id % 5) * (8.0f / 128));
    assert(glyph.vertices[0].v == (id / 5) * (8.0f / 64));
    assert(fabs(glyph.vertices[0].x - (x - 0.5f)) < 0.0001f);
    assert(glyph.vertices[0].y == y - 0.5f);
}

static void TestNumbers() {
    g_Log.draw_count = 0;
    CDesignNumber label;
    label.position.x = 100;
    label.position.y = 50;
    label.offset.x = 2;
    label.offset.y = 3;

    CNumber& number = label.number;
    number.tile.SetTexture(g_Atlas, 0, 0, 8, 8);
    number.width = 8;
    number.spacing = 2;
    number.scale.x = 1.5f;
    number.columns = 5;
    number.digits = 3;
    number.decimals = 0;
    number.show_plus = true;
    label.SetColor(0xff557799);
    assert(number.tile.vertices[2].color == 0xff557799);

    char count = 3;
    number.Bind(&count);
    assert(number.value->Integer() == 3);
    count = 5;
    assert(number.value->Floating() == 5);

    float value = 27.5f;
    number.Bind(&value);
    assert(number.value->Integer() == 27 && number.value->Floating() == value);
    label.visible = false;
    label.Draw();
    assert(g_Log.draw_count == 0);
    label.visible = true;
    label.Draw();
    assert(g_Log.draw_count == 4);
    CheckGlyph(0, 7, 90, 53);
    CheckGlyph(1, 2, 75, 53);
    CheckGlyph(2, 0, 60, 53);
    CheckGlyph(3, 10, 45, 53);

    // The fraction is truncated and the decimal point uses a narrower advance.
    g_Log.draw_count = 0;
    number.decimals = 2;
    number.digits = 0;
    value = -12.375f;
    label.Draw(5, 7);
    assert(g_Log.draw_count == 6);
    CheckGlyph(0, 7, 95, 60);
    CheckGlyph(1, 3, 80, 60);
    CheckGlyph(2, 12, 75.05f, 60);
    CheckGlyph(3, 2, 60.05f, 60);
    CheckGlyph(4, 1, 45.05f, 60);
    CheckGlyph(5, 11, 30.05f, 60);

    g_Log.draw_count = 0;
    number.DrawInteger(0, 30, 20, 0, 0);
    assert(g_Log.draw_count == 1);
    CheckGlyph(0, 0, 18, 20);

    g_Log.draw_count = 0;
    number.DrawInteger(-526, 30, 20, 2, 0);
    assert(g_Log.draw_count == 3);
    CheckGlyph(0, 6, 18, 20);
    CheckGlyph(1, 2, 3, 20);
    CheckGlyph(2, 11, -12, 20);
}

static void TestTypedLookups() {
    CDesignBase design;
    CDesignGage bar;
    CDesignNumber score;
    design.by_id[7] = &bar;
    design.by_id[14] = &score;
    CDesignGage* gage = 0;
    CDesignNumber* number = 0;
    design.Find(gage, 7);
    design.Find(number, 14);
    assert(gage == &bar && number == &score);
    design.Find(gage, 8);
    design.Find(number, 15);
    assert(!gage && !number);
}

static void TestDesignSprite() {
    CDesignSprite element;
    assert(element.visible && element.offset.x == 0 && element.offset.y == 0);
    CDesignBase design;
    design.by_id[17] = &element;
    CDesignSprite* found = 0;
    design.Find(found, 17);
    assert(found == &element);
    design.Find(found, 18);
    assert(!found);
    element.sprite.SetTexture(g_Atlas, 0, 0, 20, 12);
    element.position.x = 10.5f;
    element.position.y = 15.5f;
    element.offset.y = 4;
    element.SetScale(0, 0, 2);
    element.SetColor(0xff102030);
    g_Log.draw_count = 0;
    element.Draw(3, 5);
    assert(g_Log.draw_count == 1);
    assert(g_Log.draws[0].vertices[0].x == 13);
    assert(g_Log.draws[0].vertices[0].y == 24);
    assert(g_Log.draws[0].vertices[3].x == 53);
    assert(g_Log.draws[0].vertices[3].y == 48);
    assert(g_Log.draws[0].vertices[3].color == 0xff102030);
    element.visible = false;
    element.Draw();
    assert(g_Log.draw_count == 1);
}

int main() {
    TestLifecycle();
    AttachDevice();
    AttachAtlas();
    TestTextureBinding();
    TestFrame();
    TestBlendTransitions();
    TestDepthAndStencil();
    TestReset();
    TestPrimitives();
    TestFade();
    TestSprite();
    TestBasicSprite();
    TestTile();
    TestGage();
    TestDesign();
    TestNumbers();
    TestTypedLookups();
    TestDesignSprite();
    return 0;
}
