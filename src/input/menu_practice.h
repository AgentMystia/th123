#pragma once

#include "input/menu.h"
#include "input/menu_cursor.h"
#include "input/menu_guide.h"
#include "graphics/design_elements.h"
#include <vector>

class CBattleManagerBase;
struct PracticeSettings;

class CMenuPractice : public Menu {
public:
    enum Row {
        kResume, kWeather, kSpirit, kStance, kPosition, kGuardStyle,
        kCounterHit, kAirRecovery, kSelect, kTitle, kRowCount
    };
    typedef std::vector<CDesignSprite*> Choices;

    explicit CMenuPractice(CBattleManagerBase* battle);
    virtual ~CMenuPractice();
    virtual bool Update();
    virtual void Draw();
    void BindValue(int row);

    PracticeSettings* settings;
    MenuGuide guide;
    bool unknown_b0;
    TextureHandle weather_texture;
    CTile weather;
    unsigned char unknown_15c[4];
    CDesignBase design;
    CDesignSprite* rows[kRowCount];
    Choices choices[kRowCount];
    MenuCursor row_cursor;
    MenuCursor value_cursor;
    CBattleManagerBase* manager;
};

TH123_SIZE(CMenuPractice, 0x288);
TH123_OFFSET(CMenuPractice, weather, 0xb8);
TH123_OFFSET(CMenuPractice, design, 0x160);
TH123_OFFSET(CMenuPractice, rows, 0x194);
TH123_OFFSET(CMenuPractice, choices, 0x1bc);
TH123_OFFSET(CMenuPractice, row_cursor, 0x25c);
TH123_OFFSET(CMenuPractice, value_cursor, 0x270);
TH123_OFFSET(CMenuPractice, manager, 0x284);
