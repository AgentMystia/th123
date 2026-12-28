#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Yukari : public CharacterEx {
public:
    explicit Yukari(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void NoCardInput();
    virtual bool HandleCustomEvent(int id);

    short unknown_890;
    short unknown_892;
    bool unknown_894;
    bool unknown_895;
    float unknown_898[2];
    float unknown_8a0[2];
    short unknown_8a8[3];
    short unknown_8ae;
    short unknown_8b0;
    short unknown_8b2;
    short unknown_8b4;
    float unknown_8b8[3];
    float unknown_8c4[3];
    short unknown_8d0;
};

TH123_SIZE(Yukari, 0x8d4);

class YukariObject : public CharacterObjectEx<Yukari, YukariObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(YukariObject, 0x3ac);
