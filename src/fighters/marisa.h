#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Marisa : public CharacterEx {
public:
    explicit Marisa(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);

    short orbit_mode;
    short orbit_time;
    short orbit_attack_time;
    float orbit_angle;
    float orbit_speed;
    Vec2 orbit_center;
    bool orbit_locked;
};

TH123_OFFSET(Marisa, orbit_mode, 0x890);
TH123_OFFSET(Marisa, orbit_time, 0x892);
TH123_OFFSET(Marisa, orbit_attack_time, 0x894);
TH123_OFFSET(Marisa, orbit_angle, 0x898);
TH123_OFFSET(Marisa, orbit_speed, 0x89c);
TH123_OFFSET(Marisa, orbit_center, 0x8a0);
TH123_OFFSET(Marisa, orbit_locked, 0x8a8);
TH123_SIZE(Marisa, 0x8ac);

class MarisaObject : public CharacterObjectEx<Marisa, MarisaObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(MarisaObject, 0x3ac);
