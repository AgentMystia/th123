#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Suwako : public CharacterEx {
public:
    explicit Suwako(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);

    bool unknown_890;
    bool release_orbiting_shots;
    int curse_type;
    int bonus_condition;
    bool bonus_orbs_active;
    bool bonus_orbs_fast;
    int curse_time;
    int attack_bonus_time;
};

TH123_SIZE(Suwako, 0x8a8);
TH123_OFFSET(Suwako, release_orbiting_shots, 0x891);
TH123_OFFSET(Suwako, curse_type, 0x894);
TH123_OFFSET(Suwako, bonus_condition, 0x898);
TH123_OFFSET(Suwako, bonus_orbs_active, 0x89c);
TH123_OFFSET(Suwako, bonus_orbs_fast, 0x89d);
TH123_OFFSET(Suwako, curse_time, 0x8a0);
TH123_OFFSET(Suwako, attack_bonus_time, 0x8a4);

class SuwakoObject : public CharacterObjectEx<Suwako, SuwakoObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(SuwakoObject, 0x3ac);
