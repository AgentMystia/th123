#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Iku : public CharacterEx {
public:
    explicit Iku(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);

    int unknown_890[3];
    short evasion_time;
    short counter_time;
    short entrance_tint;
    float background_y;
};

TH123_OFFSET(Iku, evasion_time, 0x89c);
TH123_OFFSET(Iku, counter_time, 0x89e);
TH123_OFFSET(Iku, entrance_tint, 0x8a0);
TH123_OFFSET(Iku, background_y, 0x8a4);
TH123_SIZE(Iku, 0x8a8);

class IkuObject : public CharacterObjectEx<Iku, IkuObject> {
public:
    virtual void Update();
    virtual void InitializeAction();

    void SetTrailSampling(bool sample, char decay);
};

TH123_SIZE(IkuObject, 0x3ac);
