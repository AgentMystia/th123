#pragma once

#include "background/manager.h"
#include "battle/character.h"
#include "framework/asset_mode.h"
#include "texture/palette.h"

AssetMode g_AssetMode;
Palette g_Palette;

static char last_palette[MAX_PATH];
static int palette_loads;
static int pattern_loads;

bool AssetMode::LoadPalette(const char* path, Palette* palette, unsigned char depth) {
    assert(palette == &g_Palette && depth == 16);
    strcpy_s(last_palette, path);
    ++palette_loads;
    return true;
}

// Synthetic stand animations still run through the real effect pool,
// pattern player, sprite transforms and draw submission.
FrameData::FrameData()
    : origin_x(0), origin_y(0), duration(4), texture(0), x(0), y(0), width(32), height(32),
      type(kActualSize), style(0) {}

template <> void CEffectManager<CSelectObject>::LoadPatterns(const char* path) {
    assert(!strcmp(path, "data/scene/select/character/test/stand.pat"));
    ++pattern_loads;
    textures.push_back(NewTexture(32, 32));
    data.resize(3);
    for (int id = 0; id < 3; ++id) {
        PatternData& pattern = data[id];
        pattern.previous = NULL;
        pattern.next = &pattern;
        pattern.loop = id != 1;
        pattern.frames.resize(2);
        patterns[id] = &pattern;
    }
}

template <> CHandleManagerEx<CSelectObject>::~CHandleManagerEx() {
    for (unsigned i = 0; i < entries.size(); ++i) {
        assert(!generations[i]);
        ::operator delete(entries[i]);
    }
}

// These dependencies share object files with the select scene's stand player.
// A stand never uses world-space transforms or any of the battle effect types.
IEffectManager* g_EffectManager;
template <> void CEffectManager<WeatherEffectObject>::LoadPatterns(const char*) { assert(false); }
template <> void CEffectManager<InfoEffectObject>::LoadPatterns(const char*) { assert(false); }
template <> void CEffectManager<EffectObject>::LoadPatterns(const char*) { assert(false); }
template <> CHandleManagerEx<WeatherEffectObject>::~CHandleManagerEx() { assert(false); }
template <> CHandleManagerEx<InfoEffectObject>::~CHandleManagerEx() { assert(false); }
template <> CHandleManagerEx<EffectObject>::~CHandleManagerEx() { assert(false); }
void WeatherEffectObject::InitializeAction() { assert(false); }
void WeatherEffectObject::Update() { assert(false); }
void EffectObject::InitializeAction() { assert(false); }
void EffectObject::Update() { assert(false); }
void InfoEffectObject::InitializeAction() { assert(false); }
void InfoEffectObject::Update() { assert(false); }
void InfoEffectObject::Transform() { assert(false); }
bool Character::IsHit() { assert(false); return false; }
void SpriteTrail::Add(const CSpriteEx&, char) { assert(false); }
void SpriteTrail::Pop() { assert(false); }
void Camera::Apply(CSpriteEx&) { assert(false); }

Camera g_Camera;
BackgroundManager* g_BackgroundManager;
unsigned char g_StencilValue;

void BackgroundManager::TransformShadow(CEffectSprite&) { assert(false); }
void CEffectSprite::DrawGrayscale(float, float, float) { assert(false); }
void CEffectSprite::DrawTint(float, float, float, float) { assert(false); }
void CEffectSprite::DrawColor(float, float, float) { assert(false); }
