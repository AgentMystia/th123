#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Chirno : public CharacterEx {
public:
    explicit Chirno(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void NoCardInput();
    virtual bool HandleCustomEvent(int id);

    int effect_timer;
};

TH123_SIZE(Chirno, 0x894);

class ChirnoObject : public CharacterObjectEx<Chirno, ChirnoObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(ChirnoObject, 0x3ac);
