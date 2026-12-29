#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Sakuya : public CharacterEx {
public:
    explicit Sakuya(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);

    short freeze_time;
    short slow_time;
    short opponent_freeze_time;
    short unknown_896;
    short rate_bonus_time;
    short orbit_count;
    bool release_orbit;
};

TH123_SIZE(Sakuya, 0x8a0);
TH123_OFFSET(Sakuya, freeze_time, 0x890);
TH123_OFFSET(Sakuya, slow_time, 0x892);
TH123_OFFSET(Sakuya, opponent_freeze_time, 0x894);
TH123_OFFSET(Sakuya, rate_bonus_time, 0x898);
TH123_OFFSET(Sakuya, orbit_count, 0x89a);
TH123_OFFSET(Sakuya, release_orbit, 0x89c);

class SakuyaObject : public CharacterObjectEx<Sakuya, SakuyaObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(SakuyaObject, 0x3ac);
