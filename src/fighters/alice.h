#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Alice : public CharacterEx {
public:
    explicit Alice(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void NoCardInput();
    virtual bool HandleCustomEvent(int id);

    short unknown_890[4];
    short unknown_898;
    short unknown_89a;
    float unknown_89c[4];
    float unknown_8ac[4];
    bool unknown_8bc;
    bool unknown_8bd[4];
};

TH123_SIZE(Alice, 0x8c4);
TH123_OFFSET(Alice, unknown_89c, 0x89c);
TH123_OFFSET(Alice, unknown_8bd, 0x8bd);

class AliceObject : public CharacterObjectEx<Alice, AliceObject> {
public:
    virtual void Update();
    virtual void InitializeAction();

    unsigned char unknown_3ac[4];
};

TH123_SIZE(AliceObject, 0x3b0);
