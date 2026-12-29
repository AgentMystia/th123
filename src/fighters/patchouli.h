#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Patchouli : public CharacterEx {
public:
    explicit Patchouli(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);

    short spell_605_time;
    short unknown_892;
    short unknown_894[4];
    short shard_redirect_time;
    short bubble_count;
    short armor_time;
    short spell_606_time;
    float push_strength;
};

TH123_OFFSET(Patchouli, spell_605_time, 0x890);
TH123_OFFSET(Patchouli, shard_redirect_time, 0x89c);
TH123_OFFSET(Patchouli, bubble_count, 0x89e);
TH123_OFFSET(Patchouli, armor_time, 0x8a0);
TH123_OFFSET(Patchouli, spell_606_time, 0x8a2);
TH123_OFFSET(Patchouli, push_strength, 0x8a4);
TH123_SIZE(Patchouli, 0x8a8);

class PatchouliObject : public CharacterObjectEx<Patchouli, PatchouliObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(PatchouliObject, 0x3ac);
