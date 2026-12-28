// Run the sprite passes against a recording effect and the real sprite submission path.
#define CINTERFACE
#include "battle/effect_sprite.h"
#include "effects/sprite_effects.h"
#include "../graphics/test_device.h"
#include "../graphics/effect_api.h"

#include <assert.h>
#include <string.h>

CTextureManager g_TextureManager;
CRenderer g_Renderer;

// Synthetic inputs let the test verify which program is selected without loading a shader.
extern const unsigned char g_SpriteEffectSource[0x1b20] = {};
extern const unsigned char g_SecondaryEffectSource[0x684] = {};

static ID3DXEffect g_Effects[2];
static unsigned int g_Creates;
static unsigned int g_Releases;
static bool g_FailFirst;

CBaseEffect::CBaseEffect() : effect(0) {}

CBaseEffect::~CBaseEffect() {
    assert(!effect);
}

bool CBaseEffect::Create(const void* program, unsigned int size) {
    int index = g_Creates++ % 2;
    if (index == 0) {
        assert(this == &g_SpriteEffect && program == g_SpriteEffectSource);
        assert(size == sizeof(g_SpriteEffectSource));
        if (g_FailFirst) {
            return false;
        }
    } else {
        assert(this == &g_SecondarySpriteEffect && program == g_SecondaryEffectSource);
        assert(size == sizeof(g_SecondaryEffectSource));
    }
    effect = &g_Effects[index];
    return true;
}

void CBaseEffect::Release() {
    assert(this == (g_Releases % 2 ? &g_SecondarySpriteEffect : &g_SpriteEffect));
    ++g_Releases;
    effect = 0;
}

void CBaseEffect::OnDeviceLost() {}
void CBaseEffect::OnDeviceReset() {}

void CTextureManager::GetSize(TextureHandle id, unsigned int* width, unsigned int* height) {
    assert(id == 37);
    *width = *height = 256;
}

void CTextureManager::Bind(TextureHandle id, unsigned int stage) {
    assert(stage == 0 && id == 37);
    bound[stage] = id;
}

struct Record {
    bool has_color;
    float color[4];
    int region_fields;
    int pass;
    int step;
    DWORD format;
    int draws;
};

static Record g_Record;

static void StartDraw() {
    memset(&g_Record, 0, sizeof(g_Record));
    g_Record.pass = -1;
}

static HRESULT WINAPI SetFloat(ID3DXEffect* effect, D3DXHANDLE name, float value) {
    static const char* const names[] = {"x", "y", "width", "height"};
    static const float values[] = {7, 19, 64, 32};
    int index = g_Record.region_fields++;
    assert(effect == &g_Effects[0] && !g_Record.step && index < 4);
    assert(!strcmp(name, names[index]) && value == values[index]);
    return D3D_OK;
}

static HRESULT WINAPI SetVector(ID3DXEffect* effect, D3DXHANDLE name, const D3DXVECTOR4* color) {
    assert(effect == &g_Effects[0] && !g_Record.step && !strcmp(name, "v4Arg0"));
    memcpy(g_Record.color, color, sizeof(g_Record.color));
    g_Record.has_color = true;
    return D3D_OK;
}

static HRESULT WINAPI CommitChanges(ID3DXEffect*) {
    assert(!g_Record.step);
    ++g_Record.step;
    return D3D_OK;
}

static HRESULT WINAPI Begin(ID3DXEffect*, UINT* passes, DWORD flags) {
    assert(g_Record.step == 1 && !passes && !flags);
    ++g_Record.step;
    return D3D_OK;
}

static HRESULT WINAPI BeginPass(ID3DXEffect*, UINT pass) {
    assert(g_Record.step == 2);
    g_Record.pass = pass;
    ++g_Record.step;
    return D3D_OK;
}

static HRESULT WINAPI SetFormat(IDirect3DDevice9*, DWORD format) {
    g_Record.format = format;
    return D3D_OK;
}

static HRESULT WINAPI Submit(IDirect3DDevice9*, D3DPRIMITIVETYPE type, UINT count,
                             const void* data, UINT stride) {
    assert(type == D3DPT_TRIANGLESTRIP && count == 2 && stride == sizeof(SpriteVertex));
    assert(!g_Record.step || g_Record.step == 3);
    const SpriteVertex* vertices = static_cast<const SpriteVertex*>(data);
    assert(vertices[0].x == -0.5f && vertices[3].y == 31.5f);
    ++g_Record.draws;
    return D3D_OK;
}

static HRESULT WINAPI EndPass(ID3DXEffect*) {
    assert(g_Record.step == 3 && g_Record.draws == 1);
    ++g_Record.step;
    return D3D_OK;
}

static HRESULT WINAPI End(ID3DXEffect*) {
    assert(g_Record.step == 4);
    ++g_Record.step;
    return D3D_OK;
}

static void CheckDraw(int pass, bool color, float alpha = 0) {
    DWORD position = pass >= 4 ? D3DFVF_XYZW : D3DFVF_XYZRHW;
    assert(g_Record.format == (position | D3DFVF_DIFFUSE | D3DFVF_TEX1));
    assert(g_Record.draws == 1 && g_Record.pass == pass);
    assert(g_Record.step == (pass == -1 ? 0 : 5));
    assert(g_Record.region_fields == (pass >= 4 ? 4 : 0));
    assert(g_Record.has_color == color);
    if (color) {
        assert(g_Record.color[0] == 0.5f && g_Record.color[1] == -0.25f);
        assert(g_Record.color[2] == 1 && g_Record.color[3] == alpha);
    }
}

static void TestDraws() {
    CEffectSprite sprite;
    sprite.SetTexture(37, 0, 0, 64, 32, 0, 0);
    sprite.ResetTransform();
    StartDraw();
    sprite.DrawColor(0, 0, 0);
    CheckDraw(-1, false);
    StartDraw();
    sprite.DrawColor(0.5f, -0.25f, 1);
    CheckDraw(0, true);
    StartDraw();
    sprite.DrawTint(0, 0.5f, -0.25f, 1);
    CheckDraw(-1, false);
    StartDraw();
    sprite.DrawTint(0.75f, 0.5f, -0.25f, 1);
    CheckDraw(1, true, 0.75f);
    StartDraw();
    sprite.DrawGrayscale(0.5f, -0.25f, 1);
    CheckDraw(2, true);
    StartDraw();
    sprite.DrawRegion(7, 19, 64, 32);
    CheckDraw(4, false);
    StartDraw();
    sprite.DrawRegionColor(7, 19, 64, 32, 0, 0, 0);
    CheckDraw(4, false);
    StartDraw();
    sprite.DrawRegionColor(7, 19, 64, 32, 0.5f, -0.25f, 1);
    CheckDraw(5, true);
    StartDraw();
    sprite.DrawRegionGrayscale(7, 19, 64, 32, 0.5f, -0.25f, 1);
    CheckDraw(6, true);
}

int main() {
    static ID3DXEffectVtbl effect;
    effect.SetFloat = SetFloat;
    effect.SetVector = SetVector;
    effect.CommitChanges = CommitChanges;
    effect.Begin = Begin;
    effect.BeginPass = BeginPass;
    effect.EndPass = EndPass;
    effect.End = End;
    g_Effects[0].lpVtbl = &effect;
    static IDirect3DDevice9Vtbl device;
    static IDirect3DDevice9 d3d;
    device.SetFVF = SetFormat;
    device.DrawPrimitiveUP = Submit;
    d3d.lpVtbl = &device;
    g_Renderer.device = &d3d;

    g_FailFirst = true;
    bool success = InitializeSpriteEffects();
    assert(!success && g_Creates == 2 && g_SecondarySpriteEffect.effect == &g_Effects[1]);
    ReleaseSpriteEffects();
    g_FailFirst = false;
    success = InitializeSpriteEffects();
    assert(success && g_Creates == 4);
    TestDraws();
    ReleaseSpriteEffects();
    assert(g_Releases == 4);
    return 0;
}
