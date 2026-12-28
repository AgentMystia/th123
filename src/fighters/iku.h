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
    virtual void NoCardInput();
    virtual bool HandleCustomEvent(int id);

    int unknown_890[3];
    short unknown_89c[3];
    float unknown_8a4;
};

TH123_SIZE(Iku, 0x8a8);

class IkuObject : public CharacterObjectEx<Iku, IkuObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(IkuObject, 0x3ac);
