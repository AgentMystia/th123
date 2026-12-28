#include "battle/effect_manager.h"
#include "battle/object_manager_impl.h"
#include "battle/weather.h"
#include "battle/info_manager.h"

void WeatherManager::CreateEffect(short id, float x, float y, char direction, char layer) {
    effects.Create(id, x, y, direction, layer, 0);
}

void WeatherManager::DrawEffects(char layer) {
    effects.Draw(layer);
}

void CInfoManagerBase::CreateEffect(int id, float x, float y, char direction, char layer) {
    effects.Create(static_cast<short>(id), x, y, direction, layer, 0);
}

EffectObjectBase* AnimationObject::CreateEffect(short id, float x, float y, char direction,
                                                char layer) {
    return g_EffectManager->Create(id, x, y, direction, layer, this);
}

template <class T>
void CEffectManager<T>::Load(const char* path, unsigned int count) {
    LoadPatterns(path);
    this->Reserve(count);
}

template <class T>
void CEffectManager<T>::Clear() {
    this->ReleaseAll();
    for (unsigned int i = 0; i < textures.size(); ++i) {
        g_TextureManager.Release(textures.at(i));
    }
    textures.clear();
}

template <class T>
EffectObjectBase* CEffectManager<T>::Create(short id, float x, float y, char direction, char layer,
                                            AnimationObject* owner) {
    EffectObjectBase* effect = this->Acquire();
    effect->owner = owner;
    effect->textures = &textures;
    effect->patterns = &patterns;
    effect->SetAction(id);
    effect->position.x = x;
    effect->position.y = y;
    effect->direction = direction;
    effect->layer = layer;
    effect->InitializeAction();
    return effect;
}

template <class T>
void CEffectManager<T>::ClearObjects() {
    this->ReleaseAll();
}

template <class T>
void CEffectManager<T>::Update() {
    this->ForEach(&EffectObjectBase::Update);
}

template <class T>
void CEffectManager<T>::Draw(char layer) {
    this->ForEach(&EffectObjectBase::RenderLayer, layer);
}

template <class T>
void CEffectManager<T>::Detach(AnimationObject* object) {
    this->ForEach(&EffectObjectBase::Detach, object);
}

template <class T>
CEffectManager<T>::~CEffectManager() {}

// The pattern readers are still external. Instantiate only the pool and
// dispatch logic shared by the four effect types.
template <> void CEffectManager<WeatherEffectObject>::LoadPatterns(const char*);
template class CEffectManager<WeatherEffectObject>;
template <> void CEffectManager<EffectObject>::LoadPatterns(const char*);
template class CEffectManager<EffectObject>;
template <> void CEffectManager<CSelectObject>::LoadPatterns(const char*);
template class CEffectManager<CSelectObject>;
template <> void CEffectManager<InfoEffectObject>::LoadPatterns(const char*);
template class CEffectManager<InfoEffectObject>;
