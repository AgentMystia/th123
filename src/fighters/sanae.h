#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Sanae : public CharacterEx {
public:
    explicit Sanae(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void NoCardInput();
    virtual bool HandleCustomEvent(int id);

    float wind_speed;
    float wind_angle;
    char wind_direction;
    int assist_cooldowns[2];
    int assist_durations[2];
    bool assist_active[2];
    bool unknown_8ae;
};

TH123_SIZE(Sanae, 0x8b0);
TH123_OFFSET(Sanae, wind_direction, 0x898);
TH123_OFFSET(Sanae, assist_cooldowns, 0x89c);
TH123_OFFSET(Sanae, assist_durations, 0x8a4);

class SanaeObject : public CharacterObjectEx<Sanae, SanaeObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(SanaeObject, 0x3ac);
