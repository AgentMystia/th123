#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Tenshi : public CharacterEx {
public:
    explicit Tenshi(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void NoCardInput();
    virtual bool HandleCustomEvent(int id);

    float unknown_890[8];
    float unknown_8b0[12];
    float unknown_8e0[12];
    float unknown_910;
    float unknown_914;
    bool unknown_918;
    short unknown_91a;
    short unknown_91c;
    int unknown_920[3];
    bool unknown_92c;
    short unknown_92e;
};

TH123_SIZE(Tenshi, 0x930);
TH123_OFFSET(Tenshi, unknown_8e0, 0x8e0);
TH123_OFFSET(Tenshi, unknown_92e, 0x92e);

class TenshiObject : public CharacterObjectEx<Tenshi, TenshiObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(TenshiObject, 0x3ac);
