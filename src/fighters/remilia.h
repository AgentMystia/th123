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
    virtual void NoCardInput();
    virtual bool HandleCustomEvent(int id);

    short effect_timer;
};

TH123_SIZE(Remilia, 0x894);

class RemiliaObject : public CharacterObjectEx<Remilia, RemiliaObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(RemiliaObject, 0x3ac);
