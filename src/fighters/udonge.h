#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Udonge : public CharacterEx {
public:
    explicit Udonge(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);
    void RestoreOpacity();

    short unknown_890;
    short opacity;
    float opacity_scale;
    short unknown_898;
    short unknown_89a;
    float unknown_89c;
    int unknown_8a0;
    int unknown_8a4;
    short unknown_8a8;
    float unknown_8ac;
    short unknown_8b0;
    short unknown_8b2;
    bool unknown_8b4;
};

TH123_SIZE(Udonge, 0x8b8);
TH123_OFFSET(Udonge, opacity, 0x892);
TH123_OFFSET(Udonge, opacity_scale, 0x894);

class UdongeObject : public CharacterObjectEx<Udonge, UdongeObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(UdongeObject, 0x3ac);
