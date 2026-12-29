#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Aya : public CharacterEx {
public:
    explicit Aya(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);

    short stored_feathers;
    short speed_boost_time;
    short crosswind_time;
    char skill_105_locked;
};

TH123_SIZE(Aya, 0x898);
TH123_OFFSET(Aya, stored_feathers, 0x890);
TH123_OFFSET(Aya, speed_boost_time, 0x892);
TH123_OFFSET(Aya, crosswind_time, 0x894);
TH123_OFFSET(Aya, skill_105_locked, 0x896);

class AyaObject : public CharacterObjectEx<Aya, AyaObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(AyaObject, 0x3ac);
