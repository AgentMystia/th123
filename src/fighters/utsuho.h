#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Utsuho : public CharacterEx {
public:
    explicit Utsuho(PlayerInfo* player);
    virtual ~Utsuho();

    virtual void Update();
    virtual void Draw();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);

    bool limit_effects;
    TextureHandle background;
    float background_offset;
    bool unknown_89c;
    bool unknown_89d;
    int unknown_8a0;
    int unknown_8a4;
};

TH123_SIZE(Utsuho, 0x8a8);
TH123_OFFSET(Utsuho, background_offset, 0x898);
TH123_OFFSET(Utsuho, background, 0x894);

class UtsuhoObject : public CharacterObjectEx<Utsuho, UtsuhoObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(UtsuhoObject, 0x3ac);
