#pragma once

#include "battle/info_manager.h"
#include "graphics/design_elements.h"

class PlayerGauge {
public:
    enum { kSlots = 5 };

    PlayerGauge();
    ~PlayerGauge();
    void Load(char side, CDesignBase& upper, CDesignBase& lower, IEffectManager* effects);
    // Gauge adapters borrow the player's counters. They must be rebound
    // when the fighter changes.
    void Initialize(Character* player);
    void Update();
    void DrawCards(float y);
    void CreateSpiritEffect(short id, int orb);

    char side;
    float card_width;
    float card_scale;
    int hp;
    int previous_hp;
    IEffectManager* effects;
    Character* player;
    CDesignGage* health;
    CDesignGage* damage;
    CDesignGage* spirit[kSlots];
    CDesignGage* rebuilding[kSlots];
    CDesignSprite* full_orbs[kSlots];
    CDesignSprite* orbs[kSlots];
    CDesignSprite* broken_orbs[kSlots];
    CDesignGage* card_gauges[kSlots];
    CDesignSprite* card_backs[kSlots];
    CDesignSprite* cost_frames[kSlots];
    CDesignSprite* reserve_frames[kSlots];
    EffectObjectBase* card_effects[kSlots]; // Owned by the effects manager.
    CDesignSprite* markers[3];

private:
    void RetireCardEffect(int slot);
};

TH123_SIZE(PlayerGauge, 0xf8);
TH123_OFFSET(PlayerGauge, orbs, 0x60);
TH123_OFFSET(PlayerGauge, card_effects, 0xd8);

class StoryGauge {
public:
    void Load(CDesignBase& upper, CDesignBase& lower, IEffectManager* effects);
    void Initialize(Character* player);
    void Bind();
    void DrawCards(float y);
    void Update();

    unsigned char unknown_00[8];
    int hp;
    int previous_hp;
    float seconds;
    unsigned char alpha;
    IEffectManager* effects;
    Character* player;
    CDesignGage* health;
    CDesignGage* damage;
    unsigned char unknown_28[0x48];
    CDesignNumber* clock[2];
    CDesignSprite* backdrop[2];
};

TH123_SIZE(StoryGauge, 0x80);
TH123_OFFSET(StoryGauge, clock, 0x70);
TH123_OFFSET(StoryGauge, backdrop, 0x78);

class CInfoManager : public CInfoManagerBase {
public:
    CInfoManager();
    virtual ~CInfoManager();
    virtual void Load();
    virtual void Initialize();
    virtual void Update();
    virtual void Render();
    virtual void CreateSpiritEffect(int effect, int player, int orb);

    PlayerGauge gauges[2];
};

class CInfoManagerStory : public CInfoManagerBase {
public:
    CInfoManagerStory();
    virtual ~CInfoManagerStory();
    void ReplaceOpponent();
    void BindOpponent();
    virtual void Load();
    virtual void Initialize();
    virtual void Update();
    virtual void Render();
    virtual void CreateSpiritEffect(int effect, int player, int orb);

    PlayerGauge player;
    StoryGauge opponent;
};

TH123_SIZE(CInfoManager, 0x688);
TH123_SIZE(CInfoManagerStory, 0x610);
TH123_OFFSET(CInfoManager, gauges, 0x498);
TH123_OFFSET(CInfoManagerStory, opponent, 0x590);
