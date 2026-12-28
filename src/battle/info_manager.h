#pragma once

#include "battle/cards.h"
#include "battle/combo.h"
#include "battle/effect_manager.h"
#include "battle/environment.h"

#include <map>

class CardBanner {
public:
    void Initialize(CardCatalog* cards, char side);
    // A zero duration begins fading out without looking up the card.
    void Show(int id, int duration);
    void Update();
    void Render();

    CardCatalog* cards;
    CSprite background;
    CSprite title;
    int time;
    unsigned char alpha;
    unsigned char text_alpha;
    char side;
    float x;
    float y;
    float x_speed;
    float y_speed;
    float scale;
    unsigned char unknown_148[4];
    bool active;
    int duration;
};

TH123_SIZE(CardBanner, 0x154);
TH123_OFFSET(CardBanner, title, 0x98);
TH123_OFFSET(CardBanner, active, 0x14c);

extern TextureHandle g_CardBannerTexture;

// The base vtable is shared by the standard and story-mode HUDs.
class CInfoManagerBase : public Environment {
public:
    enum SpiritEffect {
        kBreakOrb = 1,
        kRestoreOrb = 2
    };

    // Construction installs the active HUD. Initialize once the players and
    // the two design files have been loaded.
    CInfoManagerBase();
    virtual ~CInfoManagerBase();
    virtual void Load();
    virtual void Clear();
    virtual void Initialize() = 0;
    virtual void Update() = 0;
    virtual void Render() = 0;
    virtual void CreateSpiritEffect(int effect, int player, int orb) = 0;

    void CreateEffect(int id, float x, float y, char direction, char layer);
    void CreateCenteredEffect(short id);
    void ShowTrackLabel(float y);

    CEffectManager<InfoEffectObject> effects;
    CDesignBase upper;
    CDesignBase lower;
    ComboLayout combo_layout;
    ComboDisplay combos[2];
    // UseCard indexes two adjacent banners beginning at HUD offset 0x1d4.
    CardBanner card_banners[2];
    CSprite* portraits[2];
    int time;
    float weather_time;
    CDesignNumber* weather_clock[2];
    int slide_time;
};

TH123_OFFSET(CInfoManagerBase, effects, 0x04);
TH123_OFFSET(CInfoManagerBase, combo_layout, 0x100);
TH123_OFFSET(CInfoManagerBase, combos, 0x16c);
TH123_OFFSET(CInfoManagerBase, card_banners, 0x1d4);
TH123_OFFSET(CInfoManagerBase, portraits, 0x47c);
TH123_OFFSET(CInfoManagerBase, slide_time, 0x494);

TH123_SIZE(CInfoManagerBase, 0x498);

extern CInfoManagerBase* g_InfoManager;
extern short g_WeatherTimer;

extern std::map<unsigned int, short> g_TrackLabels;
