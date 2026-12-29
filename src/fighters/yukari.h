#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Yukari : public CharacterEx {
public:
    explicit Yukari(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);

    short unknown_890;
    short unknown_892;
    bool unknown_894;
    bool unknown_895;
    float unknown_898[2];
    float unknown_8a0[2];
    short skill_106_count;
    short scatter_timer;
    short scatter_delay;
    short target_timer;
    short edge_timer;
    short edge_step;
    short skill_111_count;
    float unknown_8b8[3];
    float unknown_8c4[3];
    short ring_tick;
};

TH123_SIZE(Yukari, 0x8d4);
TH123_OFFSET(Yukari, skill_106_count, 0x8a8);
TH123_OFFSET(Yukari, scatter_timer, 0x8aa);
TH123_OFFSET(Yukari, scatter_delay, 0x8ac);
TH123_OFFSET(Yukari, target_timer, 0x8ae);
TH123_OFFSET(Yukari, edge_timer, 0x8b0);
TH123_OFFSET(Yukari, edge_step, 0x8b2);
TH123_OFFSET(Yukari, skill_111_count, 0x8b4);
TH123_OFFSET(Yukari, ring_tick, 0x8d0);

class YukariObject : public CharacterObjectEx<Yukari, YukariObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(YukariObject, 0x3ac);
