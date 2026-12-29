#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Meirin : public CharacterEx {
public:
    explicit Meirin(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);

    int counter_time;
};

TH123_OFFSET(Meirin, counter_time, 0x890);
TH123_SIZE(Meirin, 0x894);

class MeirinObject : public CharacterObjectEx<Meirin, MeirinObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(MeirinObject, 0x3ac);
