#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Suika : public CharacterEx {
public:
    explicit Suika(PlayerInfo* player);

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
};

TH123_SIZE(Suika, 0x898);

class SuikaObject : public CharacterObjectEx<Suika, SuikaObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(SuikaObject, 0x3ac);
