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

    short hit_effect_active;
    short stored_shots;
    bool unknown_894;
    bool unknown_895;
    float trap_x[2];
    float trap_y[2];
    short skill_106_count;
    short scatter_timer;
    short scatter_delay;
    short target_timer;
    short edge_timer;
    short edge_step;
    short skill_111_count;
    float saved_x[3];
    float saved_y[3];
    short ring_tick;
};

TH123_SIZE(Yukari, 0x8d4);
TH123_OFFSET(Yukari, hit_effect_active, 0x890);
TH123_OFFSET(Yukari, stored_shots, 0x892);
TH123_OFFSET(Yukari, trap_x, 0x898);
TH123_OFFSET(Yukari, trap_y, 0x8a0);
TH123_OFFSET(Yukari, skill_106_count, 0x8a8);
TH123_OFFSET(Yukari, scatter_timer, 0x8aa);
TH123_OFFSET(Yukari, scatter_delay, 0x8ac);
TH123_OFFSET(Yukari, target_timer, 0x8ae);
TH123_OFFSET(Yukari, edge_timer, 0x8b0);
TH123_OFFSET(Yukari, edge_step, 0x8b2);
TH123_OFFSET(Yukari, skill_111_count, 0x8b4);
TH123_OFFSET(Yukari, saved_x, 0x8b8);
TH123_OFFSET(Yukari, saved_y, 0x8c4);
TH123_OFFSET(Yukari, ring_tick, 0x8d0);

class YukariObject : public CharacterObjectEx<Yukari, YukariObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(YukariObject, 0x3ac);
