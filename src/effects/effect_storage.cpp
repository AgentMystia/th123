#include "core/slot_storage.h"

#include "battle/effect_object.h"
#include "battle/system_effect.h"

template CHandleManagerEx<CSelectObject>::~CHandleManagerEx();
template CHandleManagerEx<WeatherEffectObject>::~CHandleManagerEx();
template CHandleManagerEx<EffectObject>::~CHandleManagerEx();
template CHandleManagerEx<InfoEffectObject>::~CHandleManagerEx();
template CHandleManagerEx<SystemEffectObject>::~CHandleManagerEx();
