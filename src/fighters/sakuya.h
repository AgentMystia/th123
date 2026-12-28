#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Sakuya : public CharacterEx {
public:
    explicit Sakuya(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void NoCardInput();
    virtual bool HandleCustomEvent(int id);

    short unknown_890;
    short unknown_892;
    short unknown_894[4];
    bool unknown_89c;
};

TH123_SIZE(Sakuya, 0x8a0);

class SakuyaObject : public CharacterObjectEx<Sakuya, SakuyaObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(SakuyaObject, 0x3ac);
