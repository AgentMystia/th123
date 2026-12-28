#pragma once

#include "battle/effect_object.h"
#include "battle/object_manager.h"

// Unlike pattern effects each system effect displays its own texture.
class SystemEffectObject : public SystemEffectObjectBase {
public:
    virtual void Update();
    virtual void Initialize();

    int time;
};

TH123_SIZE(SystemEffectObject, 0x144);
TH123_OFFSET(SystemEffectObject, time, 0x140);

template <class T>
class SystemEffectManager : public TObjectManagerBase<T, SystemEffectObjectBase> {
public:
    SystemEffectObjectBase* Create(const char* path, short id, float x, float y);
};

typedef SystemEffectManager<SystemEffectObject> SystemEffects;
TH123_SIZE(SystemEffects, 0x60);
