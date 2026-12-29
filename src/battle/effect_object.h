#pragma once

#include "battle/animation.h"
#include "core/handle_manager.h"

#include <map>

class CObjectBase {
public:
    CObjectBase() {
        lifetime = 1;
    }

    int lifetime;
    ResourceHandle handle;
};

TH123_SIZE(CObjectBase, 0x08);

class PatternData {
public:
    PatternData();
    virtual ~PatternData();

    std::vector<FrameData> frames;
    bool loop;
    PatternData* previous;
    PatternData* next;
};

TH123_SIZE(PatternData, 0x20);
TH123_OFFSET(PatternData, frames, 0x04);
TH123_OFFSET(PatternData, loop, 0x14);

class EffectObjectBase : public CObjectBase, public AnimationObject {
public:
    virtual void SetSequence();
    virtual void SetSequence(short index);
    virtual bool NextSequence();
    virtual void PreviousSequence();
    virtual void SetFrame(short index);
    virtual bool NextFrame();
    virtual void PreviousFrame();
    virtual void InitializeAction() = 0;

    void LoadFrame();
    void Detach(AnimationObject* object);
    void RenderLayer(char requested_layer);

    std::map<int, PatternData*>* patterns;
    AnimationObject* owner;
    PatternData* pattern;
    char layer;
};

TH123_OFFSET(EffectObjectBase, lifetime, 0x158);
TH123_OFFSET(EffectObjectBase, patterns, 0x160);
TH123_OFFSET(EffectObjectBase, pattern, 0x168);
TH123_OFFSET(EffectObjectBase, layer, 0x16c);

class CSelectObject : public EffectObjectBase {
public:
    CSelectObject();
    virtual void Update();
    virtual void InitializeAction();
    virtual void Transform();
};

class SystemEffectObjectBase : public CObjectBase, public AnimationObjectBase {
public:
    virtual ~SystemEffectObjectBase();
    virtual void Update() = 0;
    virtual void Initialize() = 0;
    virtual void Render();

    TextureHandle texture;
    int action;
};

TH123_SIZE(SystemEffectObjectBase, 0x140);
TH123_OFFSET(SystemEffectObjectBase, texture, 0x138);

TH123_OFFSET(SystemEffectObjectBase, sprite, 0x0c);

class EffectObject : public EffectObjectBase {
public:
    virtual void Update();
    virtual void InitializeAction();

    // Action-local animation values. Their units vary across effects.
    float parameters[2];
};

class InfoEffectObject : public EffectObjectBase {
public:
    InfoEffectObject();
    virtual void Update();
    virtual void InitializeAction();
    virtual void Transform();

    void CreateHudEffect(int id, float x, float y, char direction, char layer);
    void SetFightReady(int ready);

    float slide_direction;
    float phase;
};

class WeatherEffectObject : public EffectObjectBase {
public:
    virtual void Update();
    virtual void InitializeAction();

    int state;
    int initial_weather;
    float phase;
    float unknown_17c;
};

TH123_SIZE(EffectObjectBase, 0x170);
TH123_SIZE(CSelectObject, 0x170);
TH123_SIZE(EffectObject, 0x178);
TH123_OFFSET(EffectObject, parameters, 0x170);
TH123_SIZE(InfoEffectObject, 0x178);
TH123_OFFSET(InfoEffectObject, slide_direction, 0x170);
TH123_SIZE(WeatherEffectObject, 0x180);
TH123_OFFSET(WeatherEffectObject, state, 0x170);
