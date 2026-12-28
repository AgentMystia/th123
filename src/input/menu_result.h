#pragma once

#include "graphics/design.h"
#include "input/menu.h"

class CBattleManagerBase;
class CBattleManagerStory;

class CMenuContinue : public Menu {
public:
    enum State {
        kAskSave, kChooseSave, kSaved,
        kAskContinue = 10, kChooseContinue, kFade, kRestart
    };

    explicit CMenuContinue(CBattleManagerStory* battle);
    virtual ~CMenuContinue();
    virtual bool Update();
    virtual void Draw();

    signed char state;
    CDesignBase design;
    CBattleManagerStory* manager;
};

TH123_SIZE(CMenuContinue, 0x40);
TH123_OFFSET(CMenuContinue, design, 0x08);
TH123_OFFSET(CMenuContinue, manager, 0x3c);

class CMenuEnd : public Menu {
public:
    enum State { kResults, kAskSave, kChooseSave, kSaved };

    explicit CMenuEnd(CBattleManagerBase* battle);
    virtual ~CMenuEnd();
    virtual bool Update();
    virtual void Draw();

    signed char state;
    CDesignBase design;
    CBattleManagerBase* manager;
    unsigned char unknown_40[4];
};

TH123_SIZE(CMenuEnd, 0x44);
TH123_OFFSET(CMenuEnd, design, 0x08);
TH123_OFFSET(CMenuEnd, manager, 0x3c);
