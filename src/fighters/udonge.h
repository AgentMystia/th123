#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Udonge : public CharacterEx {
public:
    explicit Udonge(PlayerInfo* player);

    virtual void Update();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);
    void RestoreOpacity();

    short unknown_890;
    short opacity;
    float opacity_scale;
    short fade_time;
    short image_time;
    float cone_angle;
    int boost_level;
    int boost_frame;
    short image_count;
    float image_spacing;
    short image_spell_time;
    short fade_spell_time;
    bool air_image_dash_used;
};

TH123_SIZE(Udonge, 0x8b8);
TH123_OFFSET(Udonge, opacity, 0x892);
TH123_OFFSET(Udonge, opacity_scale, 0x894);
TH123_OFFSET(Udonge, fade_time, 0x898);
TH123_OFFSET(Udonge, image_time, 0x89a);
TH123_OFFSET(Udonge, cone_angle, 0x89c);
TH123_OFFSET(Udonge, boost_level, 0x8a0);
TH123_OFFSET(Udonge, boost_frame, 0x8a4);
TH123_OFFSET(Udonge, image_count, 0x8a8);
TH123_OFFSET(Udonge, image_spacing, 0x8ac);
TH123_OFFSET(Udonge, image_spell_time, 0x8b0);
TH123_OFFSET(Udonge, fade_spell_time, 0x8b2);
TH123_OFFSET(Udonge, air_image_dash_used, 0x8b4);

class UdongeObject : public CharacterObjectEx<Udonge, UdongeObject> {
public:
    virtual void Update();
    virtual void InitializeAction();
};

TH123_SIZE(UdongeObject, 0x3ac);
