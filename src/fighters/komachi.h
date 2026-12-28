#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Komachi : public CharacterEx {
public:
    explicit Komachi(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void NoCardInput();
    virtual bool HandleCustomEvent(int id);

    short unknown_890;
    int effect_timer;
};

TH123_SIZE(Komachi, 0x898);

class KomachiObject : public CharacterObjectEx<Komachi, KomachiObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(KomachiObject, 0x3ac);
