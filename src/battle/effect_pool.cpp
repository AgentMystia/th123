#include "battle/effect_manager.h"
#include "battle/object_manager_impl.h"

template CSelectObject* CHandleManagerEx<CSelectObject>::Allocate(ResourceHandle*);
template void CHandleManagerEx<CSelectObject>::Free(ResourceHandle);
template EffectObject* CHandleManagerEx<EffectObject>::Allocate(ResourceHandle*);
template void CHandleManagerEx<EffectObject>::Free(ResourceHandle);
template InfoEffectObject* CHandleManagerEx<InfoEffectObject>::Allocate(ResourceHandle*);
template void CHandleManagerEx<InfoEffectObject>::Free(ResourceHandle);
template WeatherEffectObject* CHandleManagerEx<WeatherEffectObject>::Allocate(ResourceHandle*);
template void CHandleManagerEx<WeatherEffectObject>::Free(ResourceHandle);
