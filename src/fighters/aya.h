#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Aya : public CharacterEx {
public:
    explicit Aya(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void NoCardInput();
    virtual bool HandleCustomEvent(int id);

    short unknown_890;
    short unknown_892;
    short unknown_894;
    bool unknown_896;
};

TH123_SIZE(Aya, 0x898);

class AyaObject : public CharacterObjectEx<Aya, AyaObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(AyaObject, 0x3ac);
