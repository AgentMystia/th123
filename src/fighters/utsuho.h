#pragma once

#include "battle/character.h"
#include "fighters/character_object.h"

struct PlayerInfo;

class Utsuho : public CharacterEx {
public:
    explicit Utsuho(PlayerInfo* player);
    virtual ~Utsuho();

    virtual void Update();
    virtual void Draw();
    virtual void InitializeAction();
    virtual void ResetRound();
    virtual void HandleInput();
    virtual void CpuInput();
    virtual void StoryInput();
    virtual bool HandleCustomEvent(int id);

    bool limit_effects;
    TextureHandle background;
    float background_offset;
    bool release_light_shot;
    bool unknown_89d;
    int barrier_time;
    int glow_intensity;
};

TH123_SIZE(Utsuho, 0x8a8);
TH123_OFFSET(Utsuho, background_offset, 0x898);
TH123_OFFSET(Utsuho, background, 0x894);

class UtsuhoObject : public CharacterObjectEx<Utsuho, UtsuhoObject> {
public:
    virtual void Update();
    virtual void InitializeAction();

    void SetOrbitPosition(float radius, float angle, float rotation, float center_x,
                          float center_y, float scale_x, float scale_y);
};

TH123_SIZE(UtsuhoObject, 0x3ac);
