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
    virtual void NoCardInput();
    virtual bool HandleCustomEvent(int id);

    int effect_timer;
};

TH123_SIZE(Meirin, 0x894);

class MeirinObject : public CharacterObjectEx<Meirin, MeirinObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(MeirinObject, 0x3ac);
