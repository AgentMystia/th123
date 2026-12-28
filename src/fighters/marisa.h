#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Marisa : public CharacterEx {
public:
    explicit Marisa(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void NoCardInput();
    virtual bool HandleCustomEvent(int id);

    short unknown_890[3];
    float unknown_898[4];
    bool unknown_8a8;
};

TH123_SIZE(Marisa, 0x8ac);

class MarisaObject : public CharacterObjectEx<Marisa, MarisaObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(MarisaObject, 0x3ac);
