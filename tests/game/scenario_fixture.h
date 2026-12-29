#pragma once

#define CINTERFACE
#include "game/scenario.h"
#include "battle/environment.h"
#include "core/character_name.h"
#include "game/scenario_commands.h"
#include "game/character_manager.h"
#include "io/text_resource.h"
#include "input/progress.h"
#include "../graphics/device_log.h"
#include "result_design.h"

#include <vector>

namespace {

int font_changes;
int effect_resets;
int effect_layer;
int loaded;
std::vector<unsigned int> released;

TextureHandle LoadWindowTexture(const char* path, unsigned int* width, unsigned int* height) {
    if (!strcmp(path, "data/infoeffect/result/rankFont.bmp")) {
        assert(!width && !height);
        return TextureHandle(33);
    }
    static const char* names[] = {
        "windowLeft.bmp", "windowRight.bmp", "windowLoop.bmp", "windowCenter.bmp",
        "windowCenterB.bmp"
    };
    assert(loaded < 5 && std::string(path) == std::string("data/scenario/effect/") + names[loaded]);
    *width = 16 + loaded;
    *height = 32;
    return TextureHandle(++loaded);
}

} // namespace

CharacterManager* g_CharacterManager;
CharacterManager::CharacterManager() {}
CharacterManager::~CharacterManager() {}

template<>
CHandleManagerEx<SystemEffectObject>::~CHandleManagerEx() { assert(entries.empty()); }

template<>
TObjectManagerBase<SystemEffectObject, SystemEffectObjectBase>::~TObjectManagerBase() {
    assert(active.empty());
}

template<>
void TObjectManagerBase<SystemEffectObject, SystemEffectObjectBase>::ReleaseAll() {
    assert(active.empty());
    ++effect_resets;
}

template<>
void TObjectManagerBase<SystemEffectObject, SystemEffectObjectBase>::Visit(
    void (SystemEffectObjectBase::*render)()) {
    assert(active.empty() && render == &SystemEffectObjectBase::Render);
    effect_layer = g_Log.draw_count;
}

CFont::CFont() {}
CFont::~CFont() {}
void CFont::SetStyle(const FontStyle& new_style) {
    assert(new_style.face[0] && new_style.height == 24);
    ++font_changes;
}

template<>
IDirect3DTexture9** CHandleManager<IDirect3DTexture9*>::Lookup(ResourceHandle handle) {
    static IDirect3DTexture9* texture = &g_TestTexture;
    assert(handle);
    return &texture;
}

void CTextureManager::GetSize(TextureHandle texture, unsigned int* width, unsigned int* height) {
    *width = texture == 33 ? 512 : 32;
    *height = texture == 33 ? 64 : 32;
}

bool CTextureManager::Release(TextureHandle texture) {
    if (!texture)
        return false;
    for (size_t i = 0; i < released.size(); ++i)
        assert(released[i] != texture);
    released.push_back(texture);
    return true;
}

Camera g_Camera;
void CTile::Draw(float, float, int, int) { assert(false); }
void DrawMenuGears(unsigned char) { assert(false); }

GameProgress* GetGameProgress() { assert(false); return 0; }
bool GameProgress::QueueRandomReward() { assert(false); return false; }
