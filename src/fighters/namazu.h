#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Namazu : public CharacterEx {
public:
    explicit Namazu(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void NoCardInput();
    virtual bool HandleCustomEvent(int id);

    int unknown_890[4];
};

TH123_SIZE(Namazu, 0x8a0);

class NamazuObject : public CharacterObjectEx<Namazu, NamazuObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(NamazuObject, 0x3ac);
