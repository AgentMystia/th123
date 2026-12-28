#pragma once

#include "battle/weather.h"

#include <assert.h>

// The stage and effect tests drive WeatherManager at its public interface. No object
// slots should be allocated while the weather callbacks are being recorded.
template <> CHandleManagerEx<WeatherEffectObject>::~CHandleManagerEx() {
    assert(entries.empty());
}

template <> TObjectManagerBase<WeatherEffectObject, EffectObjectBase>::~TObjectManagerBase() {
    assert(active.empty());
}

template <> CEffectManager<WeatherEffectObject>::~CEffectManager() {}

template <> void CEffectManager<WeatherEffectObject>::Load(const char*, unsigned int) {
    assert(false);
}

template <> void CEffectManager<WeatherEffectObject>::Clear() {
    assert(false);
}

template <> EffectObjectBase* CEffectManager<WeatherEffectObject>::Create(
    short, float, float, char, char, AnimationObject*) {
    assert(false);
    return 0;
}

template <> void CEffectManager<WeatherEffectObject>::ClearObjects() {
    assert(false);
}

template <> void CEffectManager<WeatherEffectObject>::Update() {
    assert(false);
}

template <> void CEffectManager<WeatherEffectObject>::Draw(char) {
    assert(false);
}

template <> void CEffectManager<WeatherEffectObject>::Detach(AnimationObject*) {
    assert(false);
}
