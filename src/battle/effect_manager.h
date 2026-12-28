#pragma once

#include "battle/effect_object.h"
#include "battle/object_manager.h"

#include <deque>
#include <map>

class IEffectManager {
public:
    virtual ~IEffectManager() {}
    virtual void Load(const char* path, unsigned int count) = 0;
    virtual void Clear() = 0;
    virtual EffectObjectBase* Create(short id, float x, float y, char direction, char layer,
                                     AnimationObject* owner) = 0;
    virtual void ClearObjects() = 0;
    virtual void Update() = 0;
    virtual void Draw(char layer) = 0;
    // All four effect managers implement this slot as a no-op.
    virtual void Reserved() = 0;
    virtual void Detach(AnimationObject* owner) = 0;
};

template <class T>
class CEffectManager : public IEffectManager, public TObjectManagerBase<T, EffectObjectBase> {
public:
    virtual ~CEffectManager();
    virtual void Load(const char* path, unsigned int count);
    virtual void Clear();
    virtual EffectObjectBase* Create(short id, float x, float y, char direction, char layer,
                                     AnimationObject* owner);
    virtual void ClearObjects();
    virtual void Update();
    virtual void Draw(char layer);
    virtual void Reserved() {}
    virtual void Detach(AnimationObject* owner);

    void LoadPatterns(const char* path);
    std::vector<TextureHandle> textures;
    std::deque<PatternData> data;
    std::map<int, PatternData*> patterns;
};

typedef CEffectManager<WeatherEffectObject> WeatherEffects;
typedef CHandleManagerEx<WeatherEffectObject> WeatherEffectPool;
TH123_SIZE(WeatherEffectPool, 0x50);
TH123_SIZE(WeatherEffects, 0x94);
TH123_OFFSET(WeatherEffects, pool, 8);
TH123_OFFSET(WeatherEffects, active, 0x58);
TH123_OFFSET(WeatherEffects, textures, 0x64);
TH123_OFFSET(WeatherEffects, patterns, 0x88);

extern IEffectManager* g_EffectManager;
