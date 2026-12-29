#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Suika : public CharacterEx {
public:
    explicit Suika(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);

    short spirit_drain_time;
    short giant_time;
    bool mist_active;
};

TH123_SIZE(Suika, 0x898);
TH123_OFFSET(Suika, spirit_drain_time, 0x890);
TH123_OFFSET(Suika, giant_time, 0x892);
TH123_OFFSET(Suika, mist_active, 0x894);

class SuikaObject : public CharacterObjectEx<Suika, SuikaObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(SuikaObject, 0x3ac);
