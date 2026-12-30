#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Reimu : public CharacterEx {
public:
    explicit Reimu(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);

    short entrance_effect_spawned;
    float unknown_894[8];
    short fantasy_time;
    short fantasy_hits;
    short fantasy_hit_locked;
    bool skill_106_active;
};

TH123_SIZE(Reimu, 0x8bc);
TH123_OFFSET(Reimu, entrance_effect_spawned, 0x890);
TH123_OFFSET(Reimu, unknown_894, 0x894);
TH123_OFFSET(Reimu, fantasy_time, 0x8b4);
TH123_OFFSET(Reimu, fantasy_hits, 0x8b6);
TH123_OFFSET(Reimu, fantasy_hit_locked, 0x8b8);
TH123_OFFSET(Reimu, skill_106_active, 0x8ba);

class ReimuObject : public CharacterObjectEx<Reimu, ReimuObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(ReimuObject, 0x3ac);
TH123_OFFSET(ReimuObject, linked_parent, 0x39c);
