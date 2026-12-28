#include "battle/system_effect.h"
#include "battle/info_manager.h"
#include "battle/battle_manager.h"

SystemEffectObjectBase::~SystemEffectObjectBase() {
    g_TextureManager.Release(texture);
    texture = 0;
}

namespace {

inline void ResetFade(SystemEffectObject& effect) {
    effect.time = 0;
    effect.channels.alpha = 0;
}

__forceinline void UpdateFade(SystemEffectObject& effect, int fade_in, int hold, int fade_out) {
    unsigned char& alpha = effect.channels.alpha;
    if (effect.time == 0) {
        if (alpha <= 255 - fade_in) {
            alpha += fade_in;
        } else {
            alpha = 255;
            effect.time = 1;
        }
    } else if (++effect.time >= hold) {
        if (alpha >= fade_out) {
            alpha -= fade_out;
        } else {
            --effect.lifetime;
        }
    }
}

} // namespace

void SystemEffectObject::Initialize() {
    switch (action) {
    case 0:
        ResetFade(*this);
        break;
    case 1:
        ResetFade(*this);
        break;
    case 2:
        ResetFade(*this);
        break;
    }
}

void SystemEffectObject::Update() {
    switch (action) {
    case 0:
        UpdateFade(*this, 3, 120, 3);
        break;
    case 1:
        position.x += 0.2f;
        UpdateFade(*this, 10, 120, 5);
        break;
    case 2:
        UpdateFade(*this, 3, 180, 3);
        break;
    }
}

void InfoEffectObject::CreateHudEffect(int id, float x, float y, char direction, char layer) {
    g_InfoManager->CreateEffect(id, x, y, direction, layer);
}

void InfoEffectObject::SetFightReady(int ready) {
    g_BattleManager->fight_ready = ready;
}
