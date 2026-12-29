#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Remilia : public CharacterEx {
public:
    explicit Remilia(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);

    short drain_time;
};

TH123_OFFSET(Remilia, drain_time, 0x890);
TH123_SIZE(Remilia, 0x894);

class RemiliaObject : public CharacterObjectEx<Remilia, RemiliaObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(RemiliaObject, 0x3ac);
