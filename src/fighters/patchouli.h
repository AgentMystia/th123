#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Patchouli : public CharacterEx {
public:
    explicit Patchouli(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void NoCardInput();
    virtual bool HandleCustomEvent(int id);

    short unknown_890;
    short unknown_892;
    short unknown_894[8];
    float unknown_8a4;
};

TH123_SIZE(Patchouli, 0x8a8);

class PatchouliObject : public CharacterObjectEx<Patchouli, PatchouliObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(PatchouliObject, 0x3ac);
