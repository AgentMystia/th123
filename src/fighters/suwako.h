#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Suwako : public CharacterEx {
public:
    explicit Suwako(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void NoCardInput();
    virtual bool HandleCustomEvent(int id);

    bool unknown_890;
    bool unknown_891;
    int unknown_894;
    int unknown_898;
    bool unknown_89c;
    bool unknown_89d;
    int unknown_8a0;
    int unknown_8a4;
};

TH123_SIZE(Suwako, 0x8a8);

class SuwakoObject : public CharacterObjectEx<Suwako, SuwakoObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(SuwakoObject, 0x3ac);
