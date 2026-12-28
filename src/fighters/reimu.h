#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Reimu : public CharacterEx {
public:
    explicit Reimu(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void NoCardInput();
    virtual bool HandleCustomEvent(int id);

    short entrance_effect_spawned;
    float unknown_894[8];
    short unknown_8b4[3];
    bool unknown_8ba;
};

TH123_SIZE(Reimu, 0x8bc);
TH123_OFFSET(Reimu, entrance_effect_spawned, 0x890);
TH123_OFFSET(Reimu, unknown_894, 0x894);
TH123_OFFSET(Reimu, unknown_8ba, 0x8ba);

class ReimuObject : public CharacterObjectEx<Reimu, ReimuObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(ReimuObject, 0x3ac);
TH123_OFFSET(ReimuObject, linked_parent, 0x39c);
